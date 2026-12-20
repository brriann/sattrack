from conftest import SAMPLE_TLE
from sattrack.cli import main


def test_position(capsys):
    main(["position", "--tle", str(SAMPLE_TLE), "--time", "2008-09-20T12:25:40",
          "--lat", "38.9", "--lon", "-77"])
    out = capsys.readouterr().out
    assert "Sub-point" in out and "Observer" in out


def test_passes(capsys):
    main(["passes", "--tle", str(SAMPLE_TLE), "--time", "2008-09-20T12:00",
          "--lat", "38.9", "--lon", "-77", "--hours", "12"])
    assert "passes of ISS" in capsys.readouterr().out


def test_track_csv(tmp_path):
    out = tmp_path / "track.csv"
    main(["track", "--tle", str(SAMPLE_TLE), "--time", "2008-09-20T12:00", "--minutes", "10",
          "--csv", str(out)])
    assert len(out.read_text().strip().splitlines()) == 12
