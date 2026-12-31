<div align="center">
  <a href="https://quanux.org/HiveDB"><img src="assets/hivedb-hero-terminal.svg" width="100%" alt="QuanuX HiveDB · Window geometry · Find the closest visible sequence of prices."></a>
  <img src="assets/hivedb-pillars-matrix.svg" width="100%" alt="Query · [10, 12] · Two adjacent values → Candidate · [10, 11] · Squared distance 1 → Match · [10, 12] · Squared distance 0">
  <img src="assets/hivedb-formal-specs.svg" width="100%" alt="HiveDBGeometry · HiveDB::geometry · CMake 3.31+   /   POSIX">
</div>

<div align="center">

# QuanuX HiveDB · Window geometry

**Where has this exact move happened before?**

[Worked example](#worked-example) · [Install](#rolling-install) · [Build from source](#build-from-source) · [HiveDB core](https://github.com/QuanuX/HiveDB) · [Downloads](https://quanux.org/HiveDB#install)

</div>

A two-tick pattern describes motion through a market. Its match needs two consecutive observations the strategy could see. This module searches one verified tick snapshot using native integer values and returns the arrival bounds of each match.

## Worked example

For a target `[10, 12]` and visible values `[10, 11, 10, 12]`, the final pair ranks first at squared distance 0. The first pair ranks second at 1. If the exchange cutoff hides the third tick, the final pair becomes unavailable. The provider never joins arrivals across that gap.

[Window search](plugins/modules/geometry.cpp) · `HIVEDB_NEAREST_VALUES_V1` · D01 and D02

Specify 1–64 dimensions and 1–32 matches. Zero unused slots. Both time and arrival cutoffs are inclusive. Each result carries exact squared Euclidean distance in three words and inclusive arrival bounds. Ties favor earlier starts. Choose `vectors` for a persisted index spanning multiple rotations.

## Rolling install

This selection builds **HiveDBGeometry 0.2.0** in the HiveDB rolling distribution. The RC4 bundle pairs the 0.2.0 extensions with the 0.1.0 native SDK. On Linux or macOS, provide CMake 3.31+, a C++26 toolchain and the [prerequisites below](#build-from-source).

```sh
conda create -n hivedb --override-channels -c QuanuX/label/rolling hivedb
conda activate hivedb
hive-plugins install --plugin geometry
```

This installs the module. The read host must load the file explicitly. To install the host separately, use `hive-plugins install --plugin runtime`. Use the paths printed by the installer if your prefix or release changes. To select this frozen beta in a fresh environment, use `-c QuanuX/label/beta hivedb=0.2.0rc4` in place of the rolling channel and package above.

## Build from source

This component requires HiveDBPluginApi 0.2.0 EXACT CONFIG. Use `prerequisites` for the installed prefixes separated by semicolons and `prefix` for a new installation directory.

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_INSTALL_PREFIX="$prefix" -DCMAKE_PREFIX_PATH="$prerequisites"
cmake --build build --parallel
cmake --install build
```

Import the module target in a consuming project and resolve its installed file for your host. The example sets a path for an existing executable target named `review`.

```cmake
find_package(HiveDBGeometry 0.2.0 EXACT CONFIG REQUIRED)
target_compile_definitions(review PRIVATE
  "HIVE_MODULE_PATH=\"$<TARGET_FILE:HiveDB::geometry>\"")
```

Keep this prefix separate from earlier combined HiveDBPlugins installations. Use a consistent core mode and compatible toolchain across linked packages.

## Ownership and license

**Copyright © 2026 QuanuX.** QuanuX develops and maintains HiveDB and does not accept outside contributions.

QuanuX licenses this component under the [GNU Affero General Public License, version 3 only](LICENSE) (`AGPL-3.0-only`). See [NOTICE](NOTICE) for attribution.
