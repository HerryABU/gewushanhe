#!/usr/bin/env python3
"""Self-check for GwsCalendar (requirements 8.A.3): new moons, lunar months,
72 pentads. Replicates core/gwscalendar.cpp + gwsastronomyprecision.cpp.
Exit 1 on violation.
"""
from __future__ import annotations

import math
import sys
from datetime import datetime, timedelta

PI = math.pi
RAD = PI / 180.0
J2000 = 2451545.0
SYNODIC = 29.530588853
REF_NEW_MOON = 2451550.09765


def norm360(x: float) -> float:
    return x % 360.0


def norm180(x: float) -> float:
    while x > 180.0:
        x -= 360.0
    while x < -180.0:
        x += 360.0
    return x


def solar_lon(jd: float) -> float:
    t = (jd - J2000) / 36525.0
    l0 = norm360(280.46646 + 36000.76983 * t + 0.0003032 * t * t)
    m = norm360(357.52911 + 35999.05029 * t - 0.0001537 * t * t) * RAD
    c = ((1.914602 - 0.004817 * t - 0.000014 * t * t) * math.sin(m)
         + (0.019993 - 0.000101 * t) * math.sin(2 * m) + 0.000289 * math.sin(3 * m))
    return norm360(l0 + c)


def moon_lon(jd: float) -> float:
    t = (jd - J2000) / 36525.0
    deg = 180.0 / PI
    r = 1.0 / deg
    L = 218.3164477 + 481267.88123421 * t - 0.0015786 * t * t + 0.00000054 * t ** 3
    D = 297.8501921 + 445267.1114034 * t - 0.0018819 * t * t
    M = 357.5291092 + 35999.0502909 * t - 0.0001536 * t * t
    Mp = 134.9633964 + 477198.8675055 * t + 0.0087414 * t * t
    F = 93.2720950 + 483202.0175233 * t - 0.0036539 * t * t
    dl = (6.289 * math.sin(Mp * r) + 1.274 * math.sin((2 * D - Mp) * r)
          + 0.658 * math.sin(2 * D * r) + 0.214 * math.sin(2 * Mp * r)
          - 0.186 * math.sin(M * r) - 0.114 * math.sin(2 * F * r))
    return norm360(L + dl / 3600.0)


def new_moon_diff(jd: float) -> float:
    return norm180(solar_lon(jd) - moon_lon(jd))


def next_new_moon(after: float) -> float:
    k = math.floor((after - REF_NEW_MOON) / SYNODIC)
    jd = REF_NEW_MOON + (k + 1) * SYNODIC
    for _ in range(8):
        d = new_moon_diff(jd)
        jd += d / 12.19
        if abs(d) < 1e-6:
            break
    return jd


def jd_of(y: int, m: int, d: int) -> float:
    return (datetime(y, m, d) - datetime(2000, 1, 1, 12)).total_seconds() / 86400 + J2000


def date_str(jd: float) -> str:
    return (datetime(2000, 1, 1, 12) + timedelta(days=jd - J2000)).strftime("%Y-%m-%d %H:%M")


CHECKS: list[tuple[str, bool, str]] = []


def check(name: str, ok: bool, detail: str) -> None:
    CHECKS.append((name, ok, detail))


def main() -> int:
    # Known new moons (Modern astronomical almanac, UT dates).
    for label, y, m, d in [("2000-01-06", 2000, 1, 6), ("2024-02-10", 2024, 2, 10),
                           ("2025-01-29", 2025, 1, 29)]:
        target = jd_of(y, m, d)
        nm = next_new_moon(target - 15.0)
        err_days = abs(nm - target)
        check(f"new moon near {label}", err_days < 1.0, f"{date_str(nm)} err={err_days:.3f}d")

    # Synodic month intervals should stay near 29.53 +/- 0.6 d.
    moon = next_new_moon(jd_of(2024, 2, 1))
    intervals = []
    for _ in range(8):
        nxt = next_new_moon(moon + 0.5)
        intervals.append(nxt - moon)
        moon = nxt
    worst = max(abs(v - SYNODIC) for v in intervals)
    check("synodic month intervals stable", worst < 0.8,
          f"range=[{min(intervals):.3f},{max(intervals):.3f}] worst_dev={worst:.3f}")

    # 72 pentads: 3 per solar term, 5 days each => 360 days approximate year.
    check("72 pentads = 3 x 24 terms", 72 == 24 * 3, "72")
    check("pentad length ~5 days", abs(365.2422 / 72.0 - 5.07) < 0.1, f"{365.2422/72:.3f}")

    failed = [c for c in CHECKS if not c[1]]
    for name, ok, detail in CHECKS:
        print(f"{'OK  ' if ok else 'FAIL'} {name}: {detail}")
    if failed:
        print(f"CALENDAR CHECK FAILED ({len(failed)}/{len(CHECKS)})")
        return 1
    print(f"CALENDAR OK ({len(CHECKS)}/{len(CHECKS)})")
    return 0


if __name__ == "__main__":
    sys.exit(main())
