# sattrack: Satellite Location from Ephemeris Data

A starter project for computing satellite positions, ground tracks, look angles
and pass predictions from ephemeris data. It has two implementations of the
same algorithms:

| Directory | Language | Build | Tests |
|---|---|---|---|
| [`cpp/`](cpp/README.md) | C++17 library + `sattrack_demo` CLI | CMake ≥ 3.16 | CTest (built-in harness, no downloads) |
| [`python/`](python/README.md) | Python ≥ 3.10 package + `sattrack` CLI | pip / pyproject | pytest |

Both implementations check the same "golden" test values, so they stay
numerically in lock-step: identical state vectors to 1e-5 km and identical
pass predictions.

## Project layout
```
sattrack/
├── README.md            ← this file
├── docs/
│   ├── RESOURCES.md     ← research: NASA Fortran heritage, data sources, libraries
│   ├── ALGORITHMS.md    ← what is implemented, the equations, and accuracy limits
│   └── ROADMAP.md       ← next milestones and open questions for the SME
├── data/sample.tle      ← ISS test TLE (Spacetrack/Vallado reference example)
├── cpp/                 ← C++ library, demo app, unit tests
└── python/              ← Python package, CLI, examples, unit tests
```

## Quick start

**Linux / macOS**
```bash
# Python
cd sattrack/python
python3 -m venv .venv && source .venv/bin/activate
pip install -e ".[dev]"
pytest
sattrack passes --tle ../data/sample.tle --time 2008-09-20T12:00 --lat 38.9 --lon -77 --hours 24

# C++
cd ../cpp
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j
ctest --test-dir build --output-on-failure
./build/sattrack_demo passes --tle ../data/sample.tle --time 2008-09-20T12:00 --lat 38.9 --lon -77 --hours 24
```

**Windows (PowerShell)**
```powershell
# Python
cd sattrack\python
py -3 -m venv .venv; .\.venv\Scripts\Activate.ps1
pip install -e ".[dev]"
pytest
sattrack passes --tle ..\data\sample.tle --time 2008-09-20T12:00 --lat 38.9 --lon -77 --hours 24

# C++ (Visual Studio 2022 with "Desktop development with C++", which includes CMake)
cd ..\cpp
cmake -S . -B build
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
.\build\Release\sattrack_demo.exe passes --tle ..\data\sample.tle --time 2008-09-20T12:00 --lat 38.9 --lon -77 --hours 24
```

See each subproject's README for detailed install steps and troubleshooting.

## Current status (v0.1.0)
- TLE parsing with checksum validation (2LE and 3LE files)
- Julian dates and GMST (IAU-82)
- Kepler's equation and conversion from orbital elements to a state vector
- **Starter J2 secular propagator.** This is *not yet SGP4*. It stays within
  about 8–12 km of SGP4 over 24 h for the ISS test case (see `docs/ALGORITHMS.md`).
- Frame conversions: TEME → ECEF → WGS-84 geodetic
- Topocentric azimuth, elevation, range and range-rate, plus Doppler shift
- Pass prediction (AOS, TCA, LOS) and ground tracks
- Demo command-line tools in both languages, plus a Python ground-track plot
  and a script that compares against SGP4

The next milestone is a validated SGP4/SDP4 implementation. See `docs/ROADMAP.md`.
