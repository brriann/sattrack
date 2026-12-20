"""Command-line demo: `sattrack position|passes|track`.

Examples:
    sattrack position --tle ../data/sample.tle --time 2008-09-20T12:25:40
    sattrack passes   --tle ../data/sample.tle --lat 38.9 --lon -77.0 --time 2008-09-20T00:00 --hours 24
    sattrack track    --tle ../data/sample.tle --minutes 95 --csv track.csv
"""
from __future__ import annotations

import argparse
import csv
import sys
from datetime import datetime, timedelta, timezone

from .frames import Geodetic, doppler_shift, ecef_to_geodetic, look_angles, teme_to_ecef
from .passes import find_passes, ground_track
from .propagator import J2Propagator
from .timeutil import datetime_from_jd, julian_date
from .tle import load_tle_file


def _parse_time(s: str | None) -> datetime:
    if not s:
        return datetime.now(timezone.utc)
    dt = datetime.fromisoformat(s)
    return dt if dt.tzinfo else dt.replace(tzinfo=timezone.utc)


def _select(args):
    tles = load_tle_file(args.tle)
    if not tles:
        sys.exit(f"no TLEs found in {args.tle}")
    if args.sat:
        matches = [t for t in tles if args.sat.lower() in t.name.lower() or t.satnum == args.sat]
        if not matches:
            sys.exit(f"satellite '{args.sat}' not found")
        return matches[0]
    return tles[0]


def cmd_position(args) -> None:
    tle = _select(args)
    prop = J2Propagator(tle)
    t = _parse_time(args.time)
    jd = julian_date(t)
    r, v = prop.propagate_jd(jd)
    re, ve = teme_to_ecef(r, v, jd)
    g = ecef_to_geodetic(re)
    print(f"Satellite : {tle.name} ({tle.satnum})")
    print(f"TLE epoch : {datetime_from_jd(tle.epoch_jd):%Y-%m-%d %H:%M:%S} UTC  "
          f"(age {(jd - tle.epoch_jd):+.2f} days)")
    print(f"Time      : {t:%Y-%m-%d %H:%M:%S} UTC")
    print(f"TEME r    : {r[0]:12.3f} {r[1]:12.3f} {r[2]:12.3f} km")
    print(f"TEME v    : {v[0]:12.6f} {v[1]:12.6f} {v[2]:12.6f} km/s")
    print(f"Sub-point : lat {g.lat_deg:8.4f} deg, lon {g.lon_deg:9.4f} deg, alt {g.alt:9.3f} km")
    if args.lat is not None and args.lon is not None:
        obs = Geodetic.from_degrees(args.lat, args.lon, args.alt / 1000.0)
        la = look_angles(obs, re, ve)
        print(f"Observer  : az {la.az_deg:7.2f} deg, el {la.el_deg:7.2f} deg, "
              f"range {la.range_km:9.2f} km, range-rate {la.range_rate:7.3f} km/s")
        if args.freq:
            print(f"Doppler   : {doppler_shift(args.freq * 1e6, la.range_rate):+.1f} Hz at {args.freq} MHz")


def cmd_passes(args) -> None:
    if args.lat is None or args.lon is None:
        sys.exit("--lat and --lon are required for passes")
    tle = _select(args)
    prop = J2Propagator(tle)
    obs = Geodetic.from_degrees(args.lat, args.lon, args.alt / 1000.0)
    start = _parse_time(args.time)
    ps = find_passes(prop, obs, start, start + timedelta(hours=args.hours), args.min_el)
    print(f"{len(ps)} passes of {tle.name} above {args.min_el} deg in {args.hours} h")
    print(f"{'AOS (UTC)':20} {'AZ':>6} {'TCA (UTC)':20} {'MAXEL':>6} {'LOS (UTC)':20} {'AZ':>6} {'DUR':>6}")
    for p in ps:
        print(f"{p.aos:%Y-%m-%d %H:%M:%S}  {p.aos_azimuth_deg:6.1f} {p.tca:%Y-%m-%d %H:%M:%S}  "
              f"{p.max_elevation_deg:6.1f} {p.los:%Y-%m-%d %H:%M:%S}  {p.los_azimuth_deg:6.1f} "
              f"{p.duration.total_seconds() / 60:5.1f}m")


def cmd_track(args) -> None:
    tle = _select(args)
    prop = J2Propagator(tle)
    pts = ground_track(prop, _parse_time(args.time), args.minutes, args.step)
    out = open(args.csv, "w", newline="") if args.csv else sys.stdout
    w = csv.writer(out)
    w.writerow(["utc", "lat_deg", "lon_deg", "alt_km"])
    for t, g in pts:
        w.writerow([t.strftime("%Y-%m-%dT%H:%M:%SZ"), f"{g.lat_deg:.4f}", f"{g.lon_deg:.4f}", f"{g.alt:.3f}"])
    if args.csv:
        out.close()
        print(f"wrote {len(pts)} points to {args.csv}")


def build_parser() -> argparse.ArgumentParser:
    p = argparse.ArgumentParser(prog="sattrack", description="Satellite tracking demo")
    sub = p.add_subparsers(dest="cmd", required=True)

    def common(sp):
        sp.add_argument("--tle", required=True, help="2LE/3LE file")
        sp.add_argument("--sat", help="name substring or catalog number (default: first)")
        sp.add_argument("--time", help="ISO-8601 UTC start time (default: now)")
        sp.add_argument("--lat", type=float, help="observer latitude [deg]")
        sp.add_argument("--lon", type=float, help="observer longitude [deg, east +]")
        sp.add_argument("--alt", type=float, default=0.0, help="observer altitude [m]")

    sp = sub.add_parser("position", help="state vector, sub-point and look angles")
    common(sp)
    sp.add_argument("--freq", type=float, help="downlink frequency [MHz] for Doppler")
    sp.set_defaults(func=cmd_position)

    sp = sub.add_parser("passes", help="predict passes over an observer")
    common(sp)
    sp.add_argument("--hours", type=float, default=24.0)
    sp.add_argument("--min-el", type=float, default=10.0)
    sp.set_defaults(func=cmd_passes)

    sp = sub.add_parser("track", help="ground track as CSV")
    common(sp)
    sp.add_argument("--minutes", type=float, default=95.0)
    sp.add_argument("--step", type=float, default=60.0, help="step [s]")
    sp.add_argument("--csv", help="output file (default: stdout)")
    sp.set_defaults(func=cmd_track)
    return p


def main(argv=None) -> int:
    args = build_parser().parse_args(argv)
    args.func(args)
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
