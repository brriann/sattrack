# Roadmap

## Milestone 1: scaffolding (done, v0.1.0)
Research file, two parallel implementations (C++ and Python), unit tests,
demo CLIs, and build instructions for Windows and Linux.

## Milestone 2: production propagation (proposed)
- [ ] Port SGP4/SDP4 (Vallado 2006 or later revision) to C++ and Python, or
      wrap the official C++ code. Validate against `SGP4-VER.TLE` and the
      published `tcppver.out` results (agreement to millimetres).
- [ ] Optionally build Vallado's Fortran SGP4 and NAIF SPICELIB, and add a
      Fortran ⇄ C++ ⇄ Python regression harness.
- [ ] Load OMM (CCSDS 502.0-B-3) in XML, KVN and JSON. Support Alpha-5 and
      9-digit catalog numbers.

## Milestone 3: precision and frames
- [ ] IAU-2006/2000A precession-nutation and IERS EOP (UT1−UTC, polar motion),
      using SOFA or our own port. Convert TEME → GCRF and ITRF properly.
- [ ] Read SPK and OEM ephemerides (CSPICE / SpiceyPy) and use Lagrange or
      Hermite interpolation.
- [ ] Sun and Moon positions (DE440 via SPK) for illumination, eclipses and
      visible passes.

## Milestone 4: applications
- [ ] Live tracking from current CelesTrak data (respecting the usage policy),
      with caching.
- [ ] Multi-satellite pass scheduling and antenna pointing output.
- [ ] Optional numerical propagator (RK/DOP853) with J2–Jn, drag and SRP,
      using GEODYN and GMAT as references.

## Open questions for the subject matter expert
1. What kind of ephemeris data: TLE/OMM mean elements, SPK/OEM state tables,
   or GNSS broadcast ephemerides?
2. Accuracy requirement and prediction horizon?
3. Which orbit regimes: LEO only, or also MEO/GEO/HEO (which needs SDP4)?
4. Real-time requirements, number of satellites, and target platforms?
5. Must we interoperate with or reproduce specific legacy Fortran outputs?
