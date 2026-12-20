# Algorithms (v0.1.0)

Each algorithm below is implemented identically in `cpp/src/*.cpp` and
`python/src/sattrack/*.py`.

## Time
- **Julian date**: Vallado Algorithm 14 (valid 1900–2100). The Python version
  also converts directly from `datetime`.
- **TLE epoch**: a two-digit year (57–99 means 19xx, 00–56 means 20xx) plus a
  fractional day of year.
- **GMST**: the IAU-82 expression (Vallado `gstime`). UTC is used as a
  stand-in for UT1; the error is under 0.9 s, which is about 0.4 km at the
  equator.

## TLE parsing
The parser reads fixed-column fields. Exponent fields such as `-11606-4`
(meaning −0.11606e-4) are expanded. Each line's mod-10 checksum is verified,
with `-` counting as 1. The satellite number must match on both lines.

## Kepler / two-body
- Kepler's equation `M = E − e sin E` is solved by Newton–Raphson, starting
  from `E0 = M` (or `E0 = π` when e ≥ 0.8). Elliptic orbits only.
- Orbital elements to state vector: perifocal coordinates rotated by
  R3(−Ω) R1(−i) R3(−ω) (Vallado COE2RV).

## Starter propagator: `J2Propagator`
1. Convert the Kozai mean motion in the TLE to Brouwer mean motion `n0''` and
   semi-major axis `a0''`, exactly as SGP4's initialisation does (WGS-72).
2. Apply first-order J2 secular rates, with `p = a(1−e²)`:
   - Ω̇ = −1.5 n J2 (Re/p)² cos i
   - ω̇ = 0.75 n J2 (Re/p)² (5cos²i − 1)
   - Ṁ = n + 0.75 n J2 (Re/p)² √(1−e²) (3cos²i − 1)
3. Add the TLE `ṅ/2` term as a quadratic drift in mean anomaly.
4. Solve Kepler's equation and output the state vector in TEME.

**Not modelled:** short-period J2 terms, drag effects on a and e (B\*), J3/J4,
and deep-space resonance and lunar-solar terms (SDP4). For comparison against
SGP4, run `python/examples/compare_sgp4.py`. On the ISS test TLE the position
difference is about 8 km at epoch and about 12.5 km after 24 h.

## Frames
- **TEME → ECEF**: rotate by GMST about z. Velocity also subtracts ω⊕ × r.
  Polar motion is neglected.
- **Geodetic ↔ ECEF**: WGS-84. The inverse conversion is iterative. Height is
  computed with `h = p cosφ + z sinφ − a√(1−e² sin²φ)`, which stays well
  conditioned at the poles. A round-trip test covers the poles and GEO altitude.
- **Look angles**: ENU (east-north-up) projection of the observer-to-satellite
  vector. Azimuth is measured clockwise from north. Range-rate is the
  projection of the ECEF relative velocity.
- **Doppler**: `Δf = −f · ṙ / c`.

## Pass prediction
The search steps through time (30 s by default). It finds the mask-elevation
crossings by bisection (to 0.5 s) and the time of maximum elevation (TCA) by
golden-section search (to 0.5 s). Limitations: if a pass is still in progress
at the end of the window, it is dropped. Passes shorter than one step can be
missed, so use a smaller step for low masks.

## Test vectors used
| Test | Source | Value |
|---|---|---|
| J2000 | definition | JD 2451545.0 |
| GMST | Vallado Ex. 3-5 | 1992-08-20 12:14 UT1 → 152.578787886° |
| Kepler | Vallado Ex. 2-1 | M = 235.4°, e = 0.4 → E = 220.512074767522° |
| TLE checksum and fields | ISS reference TLE (2008-264) | checksums 7 and 7 |
| Propagator | Python ⇄ C++ golden values | t = 0 and 720 min |
| SGP4 cross-check | python-sgp4 (optional) | < 20 km over 24 h |
