"""Compare the starter J2 propagator against the reference SGP4 (python-sgp4).

    pip install sgp4
    python examples/compare_sgp4.py ../data/sample.tle --hours 24
"""
import argparse
import math
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "src"))

from sattrack import J2Propagator, load_tle_file  # noqa: E402

try:
    from sgp4.api import Satrec, WGS72
except ImportError:
    sys.exit("This example needs the reference library: pip install sgp4")


def main() -> None:
    ap = argparse.ArgumentParser()
    ap.add_argument("tle")
    ap.add_argument("--hours", type=float, default=24.0)
    ap.add_argument("--step", type=float, default=60.0, help="minutes")
    a = ap.parse_args()

    for tle in load_tle_file(a.tle):
        ref = Satrec.twoline2rv(tle.line1, tle.line2, WGS72)
        prop = J2Propagator(tle)
        print(f"\n{tle.name}: J2 starter vs SGP4 (TEME position difference)")
        print(f"{'t [min]':>8} {'|dr| km':>10}")
        t = 0.0
        while t <= a.hours * 60 + 1e-9:
            err, r_ref, _ = ref.sgp4_tsince(t)
            if err:
                print(f"{t:8.1f}  sgp4 error {err}")
                break
            r, _ = prop.propagate_minutes(t)
            d = math.dist(r, r_ref)
            print(f"{t:8.1f} {d:10.3f}")
            t += a.step


if __name__ == "__main__":
    main()
