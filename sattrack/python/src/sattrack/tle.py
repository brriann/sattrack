"""Two-Line Element set parsing (NORAD/CelesTrak format)."""
from __future__ import annotations

import math
from dataclasses import dataclass
from pathlib import Path
from typing import List, Optional

from .constants import DEG2RAD, TWO_PI, MIN_PER_DAY
from .timeutil import tle_epoch_to_jd


class TLEError(ValueError):
    pass


def tle_checksum(line: str) -> int:
    """Modulo-10 checksum over the first 68 columns ('-' counts as 1)."""
    total = 0
    for ch in line[:68]:
        if ch.isdigit():
            total += int(ch)
        elif ch == "-":
            total += 1
    return total % 10


def _implied_decimal(field: str) -> float:
    """Parse fields like ' 12345-3' meaning 0.12345e-3."""
    field = field.strip()
    if not field:
        return 0.0
    sign = -1.0 if field[0] == "-" else 1.0
    field = field.lstrip("+-")
    mantissa, exp_sign, exponent = field[:-2], field[-2], field[-1]
    value = float("0." + mantissa.replace(" ", "0")) if mantissa else 0.0
    exp = int(exponent) * (-1 if exp_sign == "-" else 1)
    return sign * value * 10.0 ** exp


@dataclass(frozen=True)
class TLE:
    name: str
    satnum: str
    epoch_jd: float
    ndot: float          # rev/day^2 (first derivative of mean motion / 2, as in TLE)
    nddot: float         # rev/day^3 (second derivative / 6)
    bstar: float         # 1/earth radii
    inclination: float   # rad
    raan: float          # rad
    eccentricity: float
    arg_perigee: float   # rad
    mean_anomaly: float  # rad
    mean_motion: float   # rad/min (Kozai mean motion, as given in the TLE)
    line1: str = ""
    line2: str = ""

    @property
    def period_minutes(self) -> float:
        return TWO_PI / self.mean_motion


def parse_tle(line1: str, line2: str, name: str = "", *, verify_checksum: bool = True) -> TLE:
    line1, line2 = line1.rstrip(), line2.rstrip()
    if len(line1) < 69 or len(line2) < 69:
        raise TLEError("TLE lines must be at least 69 characters")
    if line1[0] != "1" or line2[0] != "2":
        raise TLEError("TLE line numbers must be '1' and '2'")
    if verify_checksum:
        for ln in (line1, line2):
            if tle_checksum(ln) != int(ln[68]):
                raise TLEError(f"checksum mismatch on line {ln[0]}")
    satnum = line1[2:7].strip()
    if line2[2:7].strip() != satnum:
        raise TLEError("satellite number differs between lines")

    epoch_year = int(line1[18:20])
    epoch_day = float(line1[20:32])
    return TLE(
        name=name.strip() or satnum,
        satnum=satnum,
        epoch_jd=tle_epoch_to_jd(epoch_year, epoch_day),
        ndot=float(line1[33:43]),
        nddot=_implied_decimal(line1[44:52]),
        bstar=_implied_decimal(line1[53:61]),
        inclination=float(line2[8:16]) * DEG2RAD,
        raan=float(line2[17:25]) * DEG2RAD,
        eccentricity=float("0." + line2[26:33].strip()),
        arg_perigee=float(line2[34:42]) * DEG2RAD,
        mean_anomaly=float(line2[43:51]) * DEG2RAD,
        mean_motion=float(line2[52:63]) * TWO_PI / MIN_PER_DAY,
        line1=line1,
        line2=line2,
    )


def load_tle_file(path: str | Path) -> List[TLE]:
    """Load a 2LE or 3LE file (name lines optional)."""
    lines = [ln.rstrip() for ln in Path(path).read_text().splitlines() if ln.strip()]
    tles: List[TLE] = []
    name: Optional[str] = None
    i = 0
    while i < len(lines):
        ln = lines[i]
        if ln.startswith("1 ") and i + 1 < len(lines) and lines[i + 1].startswith("2 "):
            tles.append(parse_tle(ln, lines[i + 1], name or ""))
            name = None
            i += 2
        else:
            name = ln[2:] if ln.startswith("0 ") else ln
            i += 1
    return tles
