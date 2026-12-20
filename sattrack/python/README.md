# sattrack (Python)

A pure-Python reference implementation. The core package uses **only the
standard library**. Optional extras add pytest, the reference `sgp4` library
and matplotlib.

## Requirements
- Python 3.10 or newer (CI tests 3.10 and 3.13 on Linux and Windows)
- Linux, macOS or Windows

## Installation

### Linux / macOS
```bash
cd sattrack/python
python3 -m venv .venv
source .venv/bin/activate
python -m pip install --upgrade pip
pip install -e ".[dev]"              # core + pytest
pip install -e ".[dev,validate,plot]"   # + sgp4 cross-check + matplotlib
```

### Windows (PowerShell)
```powershell
cd sattrack\python
py -3 -m venv .venv
.\.venv\Scripts\Activate.ps1
python -m pip install --upgrade pip
pip install -e ".[dev]"
pip install -e ".[dev,validate,plot]"
```
If PowerShell refuses to run `Activate.ps1`, allow scripts for the current
user with `Set-ExecutionPolicy -Scope CurrentUser RemoteSigned`, or use
`cmd.exe` and run `.venv\Scripts\activate.bat`.

### Without installing
Every command below also works without installing anything:
```bash
PYTHONPATH=src python -m sattrack --help              # Linux/macOS
$env:PYTHONPATH="src"; python -m sattrack --help      # Windows PowerShell
```

## Running the tests
```bash
pytest            # or: python -m pytest -v
```
The SGP4 cross-check test is skipped automatically if `sgp4` is not installed.

## Demo apps
```bash
# Position, sub-satellite point, look angles and Doppler from an observer
sattrack position --tle ../data/sample.tle --time 2008-09-20T12:25:40 --lat 38.9 --lon -77 --freq 437.8

# Pass predictions for the next 24 h (10° elevation mask)
sattrack passes --tle ../data/sample.tle --time 2008-09-20T12:00 --lat 38.9 --lon -77 --hours 24

# Ground track as CSV
sattrack track --tle ../data/sample.tle --time 2008-09-20T12:00 --minutes 95 --csv track.csv

# Plot the ground track (needs matplotlib)
python examples/plot_ground_track.py ../data/sample.tle --time 2008-09-20T12:00 -o track.png

# Accuracy of the starter propagator against reference SGP4 (needs sgp4)
python examples/compare_sgp4.py ../data/sample.tle --hours 24
```
Omit `--time` to use the current time. For live tracking, download a current
TLE file (for example from https://celestrak.org/NORAD/elements/) and pass it
with `--tle`. Use `--sat` to pick a satellite by name or catalog number.

## Library use
```python
from datetime import datetime, timezone
from sattrack import J2Propagator, load_tle_file, teme_to_ecef, ecef_to_geodetic, julian_date

tle = load_tle_file("../data/sample.tle")[0]
prop = J2Propagator(tle)
t = datetime(2008, 9, 20, 13, 0, tzinfo=timezone.utc)
r, v = prop.propagate(t)                       # TEME km, km/s
r_ecef, _ = teme_to_ecef(r, v, julian_date(t))
print(ecef_to_geodetic(r_ecef).lat_deg)
```

## Layout
```
src/sattrack/  constants, timeutil, tle, kepler, propagator, frames, passes, cli
tests/         pytest unit tests (one file per module)
examples/      plot_ground_track.py, compare_sgp4.py
```
