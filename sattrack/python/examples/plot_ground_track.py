"""Plot a ground track (needs matplotlib: pip install matplotlib).

    python examples/plot_ground_track.py ../data/sample.tle --time 2008-09-20T12:00 --minutes 280 -o track.png
"""
import argparse
import sys
from datetime import datetime, timezone
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "src"))

from sattrack import J2Propagator, ground_track, load_tle_file  # noqa: E402


def main() -> None:
    ap = argparse.ArgumentParser()
    ap.add_argument("tle")
    ap.add_argument("--time", help="ISO UTC start (default now)")
    ap.add_argument("--minutes", type=float, default=280.0)
    ap.add_argument("-o", "--output", help="save to file instead of showing a window")
    a = ap.parse_args()

    try:
        import matplotlib
        if a.output:
            matplotlib.use("Agg")
        import matplotlib.pyplot as plt
    except ImportError:
        sys.exit("This example needs matplotlib: pip install matplotlib")

    start = datetime.fromisoformat(a.time).replace(tzinfo=timezone.utc) if a.time else datetime.now(timezone.utc)
    tle = load_tle_file(a.tle)[0]
    pts = ground_track(J2Propagator(tle), start, a.minutes, 30)

    fig, ax = plt.subplots(figsize=(10, 5))
    # split at the antimeridian so lines don't streak across the map
    seg_lon, seg_lat = [], []
    prev = None
    for _, g in pts:
        if prev is not None and abs(g.lon_deg - prev) > 180:
            ax.plot(seg_lon, seg_lat, color="#1f77b4", lw=1.5)
            seg_lon, seg_lat = [], []
        seg_lon.append(g.lon_deg)
        seg_lat.append(g.lat_deg)
        prev = g.lon_deg
    ax.plot(seg_lon, seg_lat, color="#1f77b4", lw=1.5)
    ax.plot(pts[0][1].lon_deg, pts[0][1].lat_deg, "o", color="#1f77b4")
    ax.set(xlim=(-180, 180), ylim=(-90, 90), xlabel="Longitude [deg]", ylabel="Latitude [deg]",
           title=f"{tle.name} ground track from {start:%Y-%m-%d %H:%M} UTC ({a.minutes:.0f} min)")
    ax.grid(True, alpha=0.3)
    ax.set_aspect("equal")
    if a.output:
        fig.savefig(a.output, dpi=120, bbox_inches="tight")
        print(f"saved {a.output}")
    else:
        plt.show()


if __name__ == "__main__":
    main()
