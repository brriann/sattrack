# sattrack (C++)

A C++17 static library (`sattrack`), a demo command-line tool
(`sattrack_demo`) and unit tests. There are **no third-party dependencies**.
The tests use a small built-in harness, so the build never needs network
access.

## Requirements
| Platform | Compiler | Build tools |
|---|---|---|
| Linux | GCC ≥ 9 or Clang ≥ 10 | CMake ≥ 3.16, make or Ninja |
| Windows | Visual Studio 2019/2022 (MSVC) **or** MSYS2 MinGW-w64 GCC | CMake ≥ 3.16 (bundled with VS) |
| macOS | Apple Clang (Xcode CLT) | CMake ≥ 3.16 |

## Installing the toolchain

### Linux (Debian/Ubuntu)
```bash
sudo apt update
sudo apt install -y build-essential cmake
```
Fedora/RHEL: `sudo dnf install -y gcc-c++ cmake make`

### Windows, option A: Visual Studio (recommended)
1. Install **Visual Studio 2022 Community** and select the workload
   **"Desktop development with C++"**. This includes MSVC and CMake.
2. Open **"Developer PowerShell for VS 2022"** from the Start menu.

You can also open the `cpp` folder directly in Visual Studio
(File → Open → Folder). VS detects `CMakeLists.txt`, and the targets appear in
the Run dropdown.

### Windows, option B: MSYS2 / MinGW-w64
```bash
# in the "MSYS2 UCRT64" shell
pacman -S --needed mingw-w64-ucrt-x86_64-gcc mingw-w64-ucrt-x86_64-cmake mingw-w64-ucrt-x86_64-ninja
```

## Build, test, run

### Linux / macOS / MSYS2
```bash
cd sattrack/cpp
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release      # add -G Ninja if you prefer
cmake --build build -j
ctest --test-dir build --output-on-failure          # or ./build/sattrack_tests
./build/sattrack_demo position --tle ../data/sample.tle --time 2008-09-20T12:25:40 --lat 38.9 --lon -77 --freq 437.8
./build/sattrack_demo passes   --tle ../data/sample.tle --time 2008-09-20T12:00 --lat 38.9 --lon -77 --hours 24
./build/sattrack_demo track    --tle ../data/sample.tle --time 2008-09-20T12:00 --minutes 95 > track.csv
```

### Windows (Developer PowerShell, MSVC)
```powershell
cd sattrack\cpp
cmake -S . -B build
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
.\build\Release\sattrack_demo.exe passes --tle ..\data\sample.tle --time 2008-09-20T12:00 --lat 38.9 --lon -77 --hours 24
```
With MSVC the build is multi-config, so the configuration is chosen at build
time (`--config Release`) and binaries go to `build\Release\`.

### Install (optional)
```bash
cmake --install build --prefix ./install     # Windows: add --config Release
```
This installs `include/sattrack/*.hpp`, `lib/sattrack` and `bin/sattrack_demo`.

## CMake options
| Option | Default | Meaning |
|---|---|---|
| `SATTRACK_BUILD_TESTS` | ON | build `sattrack_tests` and register it with CTest |
| `SATTRACK_BUILD_APPS` | ON | build `sattrack_demo` |

## Using the library
```cpp
#include "sattrack/sattrack.hpp"
using namespace sattrack;

Tle tle = load_tle_file("../data/sample.tle").front();
J2Propagator prop(tle);
double jd = jd_from_calendar(2008, 9, 20, 13, 0, 0);
StateVector ecef = teme_to_ecef(prop.propagate_jd(jd), jd);
Geodetic g = ecef_to_geodetic(ecef.r);
```
From another CMake project: `add_subdirectory(path/to/sattrack/cpp)` then
`target_link_libraries(myapp PRIVATE sattrack)`.

## Layout
```
include/sattrack/  public headers (sattrack.hpp is the umbrella header)
src/               implementation
apps/              sattrack_demo.cpp
tests/             test_framework.hpp (mini harness), test_*.cpp
```
