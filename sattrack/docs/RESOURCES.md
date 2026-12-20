# Satellite Ephemeris & Tracking — Research Resources

*Initial research round, compiled 2026-12-20. Versions and release dates were
current as far as the research could confirm; check each link before you rely
on it. Items marked **(unverified)** need a follow-up.*

---

## 1. Legacy NASA (and related) Fortran work

This is the main question for the first round: what NASA and its partners have
already written in Fortran for ephemerides and orbit propagation.

### 1.1 SPICE Toolkit: SPICELIB (NASA JPL / NAIF), Fortran 77
The core NASA toolkit for ephemerides and geometry. It reads SPK (ephemeris),
CK (attitude), PCK, FK, IK and LSK kernels. The original code base is Fortran 77.
CSPICE (C) is generated from it with `f2c`, and the IDL and MATLAB bindings are
built on CSPICE.
- Toolkit downloads (Fortran, C, IDL, MATLAB, all platforms): https://naif.jpl.nasa.gov/naif/toolkit
  - The current listed version is **N0067** (January 2022).
  - Linux gfortran 64-bit: `https://naif.jpl.nasa.gov/pub/naif/toolkit/FORTRAN/PC_Linux_gfortran_64bit/packages/toolkit.tar.Z`
  - Windows Intel Fortran 64-bit: `https://naif.jpl.nasa.gov/pub/naif/toolkit/FORTRAN/PC_Windows_IFORT_64bit/packages/`
- Toolkit description: https://naif.jpl.nasa.gov/pub/naif/toolkit_docs/FORTRAN/info/dscriptn.html
- Most-used SPICELIB routines (API index): https://naif.jpl.nasa.gov/pub/naif/toolkit_docs/FORTRAN/info/mostused.html
- SPK Required Reading (the ephemeris file format): https://naif.jpl.nasa.gov/pub/naif/toolkit_docs/FORTRAN/req/spk.html
- NAIF home, with tutorials and generic kernels: https://naif.jpl.nasa.gov/naif
- Generic kernels (planetary SPKs, leap seconds, Earth orientation): https://naif.jpl.nasa.gov/pub/naif/generic_kernels/
- Python wrapper (community): **SpiceyPy**, https://github.com/AndrewAnnex/SpiceyPy

**Relevance:** If the use case involves precise spacecraft ephemerides
(SPK files from a mission, or JPL Horizons output), SPICE is the reference
implementation. For C++ we can link CSPICE; for Python we can use SpiceyPy.

### 1.2 JPL Development Ephemerides (DE440/DE441): Fortran readers
These are planetary and lunar ephemerides. They matter for Sun and Moon
positions (satellite illumination, eclipses, third-body perturbations).
- Export overview: https://ssd.jpl.nasa.gov/planets/eph_export.html
- Fortran conversion and reader programs (`testeph.f`, `asc2eph.f`):
  https://ssd.jpl.nasa.gov/ftp/eph/planets/fortran/
  - User guide: https://ssd.jpl.nasa.gov/ftp/eph/planets/fortran/userguide.txt
  - Caveat: the Fortran binary readers do not detect byte order (endianness).
    JPL recommends the machine-independent SPK (`.bsp`) files instead:
    https://ssd.jpl.nasa.gov/ftp/eph/planets/bsp/
- DE440/DE441 description: https://ssd.jpl.nasa.gov/doc/de440_de441.html
- Park et al. (2021), *AJ* 161:105: https://ui.adsabs.harvard.edu/abs/2021AJ....161..105P
- C/C++ reader (Project Pluto): https://projectpluto.com/jpl_eph.htm

### 1.3 GEODYN II (NASA GSFC), Fortran
GSFC's precision orbit determination (POD) and geodetic parameter estimation
system, in use since the 1970s. A modified "SGP version" was released publicly
under the **BSD 3-Clause** license (copyright University of Maryland, 2019).
It contains three programs: TDF, GEODYN_IIS and GEODYN_IIE.
- Overview: https://space-geodesy.gsfc.nasa.gov/techniques/tools/GEODYN/GEODYN.html
- Public release notice: https://earth.gsfc.nasa.gov/geo/projects/sgp/updates/sgp-version-geodyn-software-now-publicly-available
- Volume 1 documentation (PDF): https://earth.gsfc.nasa.gov/sites/default/files/neptune/files/geodyn_vol1.pdf
- AGU 2024 poster: https://ntrs.nasa.gov/citations/20240015628
- 1975 NASA report on the original Fortran structure: https://ntrs.nasa.gov/citations/19750002902

**Relevance:** This is the reference for high-fidelity force models (gravity
field, drag, solar radiation pressure) and orbit determination, if the use case
grows beyond TLE-based tracking.

### 1.4 Spacetrack Report #3: SGP / SGP4 / SDP4 (NORAD/USAF), FORTRAN IV
Not NASA code, but it is the standard propagator for TLE (two-line element)
data, which is what every public satellite-tracking application uses.
- Hoots & Roehrich (1980), *Spacetrack Report No. 3*, with FORTRAN IV listings:
  https://celestrak.org/NORAD/documentation/ (also archived at
  https://archive.aoe.vt.edu/cliff/aoe4134/spacetrk.pdf)
- Vallado, Crawford, Hujsak & Kelso (2006), *Revisiting Spacetrack Report #3*,
  AIAA 2006-6753. Provides cleaned-up code in **Fortran**, C++, Pascal and MATLAB,
  with test cases (`SGP4-VER.TLE`) and expected outputs:
  https://celestrak.org/publications/AIAA/2006-6753/
  - FAQ (license: no license; citation requested):
    https://celestrak.org/publications/AIAA/2006-6753/faq.php
- Vallado's software page (current code downloads): https://celestrak.org/software/vallado-sw.php **(unverified URL; older references use `celestrak.com/software/vallado-sw.asp`)**
- Background: https://en.wikipedia.org/wiki/Simplified_perturbations_models

**Relevance:** This is the most likely core algorithm for "satellite location
from ephemeris data" if the data are TLEs or OMMs. Our next milestone is to
port or wrap SGP4 and validate it against Vallado's test vectors.

### 1.5 Other NASA Fortran orbit codes (historical and current)
- **Orbit Lifetime Monte Carlo (OLMC)**, NASA LaRC, Fortran, built on Langley's
  long-term propagator "Orbital Lifetime": https://software.nasa.gov/software/LAR-17498-1
- **N-body code**, NASA TN D-1730 (1963), a general Fortran program for space
  mechanics problems (IBM 7090). Search NTRS: https://ntrs.nasa.gov
- **NASA CR-144941**, user's manual for a Fortran program that computes secular
  changes in mean orbital elements and orbital lifetime. Search NTRS.
- **ASOP**, a JSC satellite orbit predictor in UNIVAC FORTRAN-V. Search NTRS.
- **GTDS** (Goddard Trajectory Determination System), Fortran. The DSST
  semi-analytical theory came out of GTDS. **No public release found.**
  Orekit has a Java port of DSST.
- **COSMIC**, NASA's historical software clearinghouse that distributed many
  Fortran orbit codes. Its successor is the NASA Software Catalog:
  https://software.nasa.gov
- NASA/TM-2018-219992, GRC/SCENIC orbit-propagation front-end built from
  internal and open-source code: https://ntrs.nasa.gov/citations/20180008672

### 1.6 Related non-NASA Fortran libraries
- **IAU SOFA** (Standards of Fundamental Astronomy), Fortran 77 and ANSI C:
  time scales, precession and nutation, Earth rotation, frame transformations.
  Latest Fortran release: 2023-10-11. https://iausofa.org/
  - Modern Fortran refactor (community): https://github.com/jacobwilliams/astro-fortran
- **NOVAS F3.1** (US Naval Observatory), mostly Fortran 77. Positional astronomy;
  used to produce *The Astronomical Almanac*. Also has C and Python editions.
  - https://aa.usno.navy.mil/software/novasf_intro
  - User's Guide (PDF): https://aa.usno.navy.mil/downloads/novas/novas.pdf

---

## 2. Modern NASA tools (non-Fortran)
- **GMAT** (General Mission Analysis Tool), NASA GSFC, C++, open source.
  Latest catalog release R2026. https://software.nasa.gov/software/GSC-19640-1
  - Source: https://sourceforge.net/projects/gmat/
  - Project page: https://etd.gsfc.nasa.gov/capabilities/capabilities-listing/general-mission-analysis-tool-gmat/
- **Orbit Determination Toolbox (ODTBX)**, NASA GSFC, MATLAB/Java:
  https://software.nasa.gov/software/GSC-15728-1
- **JPL Horizons**, an ephemeris service for planets, moons and spacecraft
  (outputs SPK and vector tables): https://ssd.jpl.nasa.gov/horizons/
- **NASA CDDIS**, the archive for GNSS precise orbits (SP3) and broadcast
  ephemerides (RINEX nav): https://cddis.nasa.gov

---

## 3. Data sources and formats
- **CelesTrak GP data** (TLE, OMM XML/KVN/JSON/CSV):
  https://celestrak.org/NORAD/documentation/gp-data-formats.php
  - Element sets: https://celestrak.org/NORAD/elements/
  - Usage policy (rate limits): https://celestrak.org/usage-policy.php
  - Five-digit catalog-number exhaustion and why to move to OMM:
    https://celestrak.org/NORAD/documentation/sup-gp-queries.php
- **Space-Track.org** (US Space Force, account required): https://www.space-track.org
- **CCSDS 502.0-B-3** (Orbit Data Messages: OEM, OMM, OPM): https://public.ccsds.org
- **IERS Earth orientation parameters** (UT1-UTC, polar motion): https://www.iers.org
- **GPS broadcast ephemeris**, IS-GPS-200 interface specification:
  https://www.gps.gov/technical/icwg/ . RINEX formats: https://igs.org/formats-and-standards/

> **Open question for the subject matter expert:** "Ephemeris data" can mean
> (a) TLE/OMM mean elements (SGP4), (b) SPK/OEM state-vector tables
> (interpolation, SPICE), or (c) GNSS broadcast ephemerides (Keplerian plus
> harmonic corrections, IS-GPS-200). The algorithms differ, so this choice
> decides milestone 2.

---

## 4. Open-source libraries (reference and validation)
| Library | Language | Notes |
|---|---|---|
| python-sgp4 (B. Rhodes) | Python/C++ | Wraps Vallado's official C++ SGP4. https://github.com/brandon-rhodes/python-sgp4 |
| Skyfield | Python | Built on sgp4; handles frames, passes and illumination. https://rhodesmill.org/skyfield/earth-satellites.html |
| SpiceyPy | Python | SPICE wrapper. |
| Orekit | Java | Full astrodynamics library, including DSST and SGP4. https://www.orekit.org |
| dnwrnr/sgp4 | C++ | Lightweight C++ SGP4. https://github.com/dnwrnr/sgp4 |
| CSPICE | C | Official NAIF C toolkit. |
| poliastro (archived) | Python | Notes on OMM/TLE loading. https://docs.poliastro.space |

## 5. Textbooks and references
- D. A. Vallado, *Fundamentals of Astrodynamics and Applications*, 4th/5th ed.
  The source of the GMST, Kepler and frame algorithms used in this scaffold.
- O. Montenbruck & E. Gill, *Satellite Orbits: Models, Methods and Applications*.
- Bate, Mueller & White, *Fundamentals of Astrodynamics* (Dover).
- IERS Conventions (2010), Technical Note 36.
