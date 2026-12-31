// Copyright (c) 2026 QuanuX
// SPDX-License-Identifier: AGPL-3.0-only
#include "distance.hpp"

#include <algorithm>
#include <cstddef>
#include <cstring>
#include <new>

namespace {
using hivedb::plugins::distance::accumulate;
using hivedb::plugins::distance::nearer;
using Query = hivedb_nearest_query_v1;
using Match = hivedb_neighbor_v1;
using Result = hivedb_nearest_result_v1;
using View = hivedb_plugin_snapshot_v1;
static_assert(sizeof(Query) == 536 && sizeof(Match) == 40 && sizeof(Result) == 1288);

void search(const View &source, const Query &q, Result &out) noexcept {
  auto *heap = out.matches;
  std::size_t run = 0;
  for (std::size_t i = 0; i < source.count; ++i) {
    const auto &last = source.rows[i];
    if (last.arrival_seq > q.known_through)
      break;
    if (last.exchange_ns > q.exchange_ns) {
      run = 0; // A hidden observation breaks adjacency, even for a late next tick.
      continue;
    }
    if (++run < q.dimensions)
      continue;
    const auto *first = source.rows + (i + 1 - q.dimensions);
    Match m{0, 0, 0, first->arrival_seq, last.arrival_seq};
    const bool full = out.count == q.k;
    for (std::size_t j = 0; j < q.dimensions; ++j) {
      accumulate(m, first[j].value, q.values[j]);
      // A partial sum can only increase, and an earlier window wins every tie.
      if (full && !nearer(m, heap[0]))
        break;
    }
    if (full) {
      if (!nearer(m, heap[0]))
        continue;
      std::pop_heap(heap, heap + out.count, nearer);
      --out.count;
    }
    heap[out.count++] = m;
    std::push_heap(heap, heap + out.count, nearer);
  }
  std::sort_heap(heap, heap + out.count, nearer);
}

int32_t HIVEDB_PLUGIN_CALL create(const View *source, void **out) noexcept {
  if (!out)
    return HIVEDB_PLUGIN_ERROR;
  *out = nullptr;
  if (!source || source->size != sizeof(*source) ||
      (source->format != HIVEDB_PLUGIN_D01 && source->format != HIVEDB_PLUGIN_D02) ||
      (source->count && !source->rows) || source->count > SIZE_MAX / sizeof(*source->rows))
    return HIVEDB_PLUGIN_ERROR;
  *out = new (std::nothrow) View(*source);
  return *out ? HIVEDB_PLUGIN_OK : HIVEDB_PLUGIN_ERROR;
}

int32_t HIVEDB_PLUGIN_CALL invoke(void *context, const void *input, void *output) noexcept {
  if (!context || !input || !output)
    return HIVEDB_PLUGIN_ERROR;
  Query q;
  std::memcpy(&q, input, sizeof q);
  if (!q.dimensions || q.dimensions > HIVEDB_GEOMETRY_MAX_DIMENSIONS_V1 || !q.k ||
      q.k > HIVEDB_GEOMETRY_MAX_MATCHES_V1)
    return HIVEDB_PLUGIN_ERROR;
  Result result{};
  search(*static_cast<const View *>(context), q, result);
  if (!result.count)
    return HIVEDB_PLUGIN_EMPTY;
  std::memcpy(output, &result, sizeof result);
  return HIVEDB_PLUGIN_OK;
}

void HIVEDB_PLUGIN_CALL destroy(void *context) noexcept { delete static_cast<View *>(context); }
} // namespace

extern "C" HIVEDB_PLUGIN_EXPORT const hivedb_plugin_descriptor_v1 *HIVEDB_PLUGIN_CALL
hivedb_plugin_query_v1() noexcept {
  static constexpr hivedb_plugin_descriptor_v1 descriptor{sizeof(hivedb_plugin_descriptor_v1),
                                                          HIVEDB_PLUGIN_ABI_V1,
                                                          HIVEDB_PLUGIN_CORE_V010,
                                                          HIVEDB_PLUGIN_READ_ONLY,
                                                          HIVEDB_PLUGIN_D01 | HIVEDB_PLUGIN_D02,
                                                          sizeof(Query),
                                                          sizeof(Result),
                                                          0,
                                                          HIVEDB_NEAREST_VALUES_V1,
                                                          "geometry",
                                                          create,
                                                          invoke,
                                                          destroy};
  return &descriptor;
}
