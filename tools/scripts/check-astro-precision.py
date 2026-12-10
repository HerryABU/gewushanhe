#!/usr/bin/env python3
"""Numerical self-check for GwsAstroPrecision (requirements 8.A.2 / 8.A.3).

Replicates the C++ formulas in core/gwsastronomyprecision.cpp and checks them
against authoritative astronomy values. Exit 1 on violation (CI gate).

IMPORTANT reference-value semantics (learned the hard way):
  - Saemundsson refraction at the horizon is ~29 arcmin (NOT the 34' standard
    atmosphere value; Saemundsson underestimates at very low altitude).
  - Solar angular diameter varies perihelion/aphelion by ~3.4% peak-to-peak,
    which the requirement expresses as +/-1.7% HALF-amplitude about the mean.
  - Irradiance differs perihelion vs aphelion by ~6.9% PEAK-TO-PEAK, while the
    ratio to 1 AU is only ~+3.4% at perihelion.
  - At the spring equinox the ecliptic longitude is 0 deg; a computed 360 deg
    is the SAME angle (mod 360), not an error.
"""
from __future__ import annotations

import math
import sys
from datetime import datetime, timedelta

PI = math.pi
DEG = 180.0 / PI
RAD = PI / 180.0
J2000 = 2451545.0
TROPICAL_YEAR = 365.2421897


def norm360(x: float) -> float:
    return x % 360.0


def centuries(jd: float) -> float:
    return (jd - J2000) / 36525.0


def gmst_deg(jd: float) -> float:
    t = centuries(jd)
    return norm360(280.46061837 + 360.98564736629 * (jd - J2000)
                   + 0.000387933 * t * t - t ** 3 / 38710000.0)


def refraction_arcmin(true_alt_deg: float) -> float:
    if true_alt_deg <= 0.0:
        return 0.0
    h = true_alt_deg
    denom = math.tan((h + 10.3 / (h + 5.11)) * RAD)
    return 1.02 / denom if denom else 0.0


def earth_sun_distance_au(jd: float) -> float:
    t = centuries(jd)
    m = norm360(357.52911 + 35999.05029 * t - 0.0001537 * t * t) * RAD
    return 1.000001018 * (1.0 - 0.016708634 * math.cos(m) - 0.000042037 * math.cos(2 * m))


def solar_diameter_arcsec(jd: float) -> float:
    return 2.0 * math.asin(0.00465047 / earth_sun_distance_au(jd)) * DEG * 3600.0


def solar_longitude_deg(jd: float) -> float:
    t = centuries(jd)
    l0 = norm360(280.46646 + 36000.76983 * t + 0.0003032 * t * t)
    m = norm360(357.52911 + 35999.05029 * t - 0.0001537 * t * t) * RAD
    c = ((1.914602 - 0.004817 * t - 0.000014 * t * t) * math.sin(m)
         + (0.019993 - 0.000101 * t) * math.sin(2 * m)
         + 0.000289 * math.sin(3 * m))
    return norm360(l0 + c)


def precession_deg(jd: float) -> float:
    t = centuries(jd)
    # IAU1976 general precession in longitude: 5028.796"/century = 50.29"/yr
    return 1.3968878 * t + 0.0003864 * t * t + 0.0000183 * t ** 3


def solar_term_jd(year: int, idx: int) -> float:
    target = 15.0 * idx
    jd_jan1 = (367.0 * year - math.floor(7.0 * (year + math.floor((1 + 9) / 12)) / 4.0)
               + math.floor(275.0 / 9.0) + 1721013.5)
    guess = jd_jan1 + TROPICAL_YEAR * 15.0 * idx / 360.0 + 80.0
    lo, hi = guess - 20.0, guess + 20.0

    def diff(jd: float) -> float:
        d = solar_longitude_deg(jd) - target
        return d - 360.0 if d > 180.0 else (d + 360.0 if d < -180.0 else d)

    for _ in range(60):
        mid = (lo + hi) * 0.5
        if diff(mid) < 0.0:
            lo = mid
        else:
            hi = mid
    return (lo + hi) * 0.5


CHECKS: list[tuple[str, bool, str]] = []


def check(name: str, ok: bool, detail: str) -> None:
    CHECKS.append((name, ok, detail))


def main() -> int:
    v = gmst_deg(J2000)
    check("GMST at J2000 = 280.4606 deg", abs(v - 280.4606) < 0.01, f"{v:.4f}")

    v = refraction_arcmin(0.0001)
    check("Saemundsson refraction at horizon ~29 arcmin", 28.0 < v < 31.0, f"{v:.2f}")
    v = refraction_arcmin(45.0)
    check("Saemundsson refraction at 45 deg ~1 arcmin", 0.9 < v < 1.1, f"{v:.3f}")
    check("refraction below horizon = 0", refraction_arcmin(-5.0) == 0.0, "0")

    peri_d = solar_diameter_arcsec(2461044.5)   # ~2026-01-03 perihelion
    aph_d = solar_diameter_arcsec(2461226.5)    # ~2026-07-04 aphelion
    half_amp = (peri_d - aph_d) / (peri_d + aph_d) * 100.0
    check("solar diameter +/-1.7% half-amplitude", 1.5 < half_amp < 1.8,
          f"peri={peri_d:.0f}\" aph={aph_d:.0f}\" half={half_amp:.2f}%")

    ratio_peri = 1.0 / earth_sun_distance_au(2461044.5) ** 2
    ratio_aph = 1.0 / earth_sun_distance_au(2461226.5) ** 2
    diff_pct = (ratio_peri - ratio_aph) * 100.0
    check("irradiance peri-vs-aph difference ~6.9%", 6.5 < diff_pct < 7.2,
          f"peri={ratio_peri:.4f} aph={ratio_aph:.4f} diff={diff_pct:.2f}%")

    v = solar_longitude_deg(2460391.5)
    dist = min(v, 360.0 - v)
    check("2024 spring equinox longitude ~0 (360==0)", dist < 2.0, f"{v:.2f}")

    jd_solstice = solar_term_jd(2026, 6)   # term 6 = summer solstice (lambda=90)
    v = solar_longitude_deg(jd_solstice)
    check("2026 summer solstice (binary-searched) longitude ~90", 89.99 < v < 90.01, f"{v:.2f}")

    v = precession_deg(J2000 + 365.2422) * 3600.0
    check("precession ~50.3 arcsec/year", 50.0 < v < 51.0, f"{v:.2f}\"")

    for year, idx, label in [(2024, 0, "spring equinox"), (2024, 12, "autumn equinox")]:
        jd = solar_term_jd(year, idx)
        lon = solar_longitude_deg(jd) % 360.0
        target = 15.0 * idx
        err = min(abs(lon - target), 360.0 - abs(lon - target))
        dt = datetime(2000, 1, 1, 12) + timedelta(days=jd - J2000)
        check(f"{year} {label} solar term longitude matches", err < 0.01,
              f"{dt.date()} lon={lon:.3f} err={err:.4f}")

    # Planet retrograde: replicate the C++ geocentric longitude rate and verify
    # Mars is retrograde ~9% of a synodic period (NOT hard-coded per date).
    def geo_rate(a: float, e: float, m0: float, jd: float) -> float:
        step = 0.5

        def geo(j: float) -> float:
            me = norm360(357.529 + 0.98560028 * (j - J2000)) * RAD
            le = norm360(280.459 + 0.98564736 * (j - J2000))
            re = 1.000001018 * (1.0 - 0.016708634 * math.cos(me))
            ex, ey = re * math.cos(le * RAD), re * math.sin(le * RAD)
            n = m0 + 360.0 / (TROPICAL_YEAR * a ** 1.5) * (j - J2000)
            mp = norm360(n) * RAD
            ecc = mp + e * math.sin(mp) * (1.0 + e * math.cos(mp))
            nu = 2.0 * math.atan2(math.sqrt(1 + e) * math.sin(ecc / 2),
                                  math.sqrt(1 - e) * math.cos(ecc / 2))
            rr = a * (1.0 - e * math.cos(ecc))
            px, py = rr * math.cos(nu), rr * math.sin(nu)
            return norm360(math.atan2(py - ey, px - ex) * DEG)

        before, after = geo(jd - step), geo(jd + step)
        d = after - before
        if d > 180.0:
            d -= 360.0
        if d < -180.0:
            d += 360.0
        return d / (2.0 * step)

    retro = sum(1 for jd in range(2460000, 2460800, 3) if geo_rate(1.5237, 0.0934, 19.4, jd) < 0)
    total = len(range(2460000, 2460800, 3))
    pct = 100.0 * retro / total
    check("Mars retrograde ~9% of synodic cycle (derived, not scripted)", 3.0 < pct < 18.0,
          f"{pct:.1f}% ({retro}/{total})")

    failed = [c for c in CHECKS if not c[1]]
    for name, ok, detail in CHECKS:
        print(f"{'OK  ' if ok else 'FAIL'} {name}: {detail}")
    if failed:
        print(f"ASTRO PRECISION CHECK FAILED ({len(failed)}/{len(CHECKS)})")
        return 1
    print(f"ASTRO PRECISION OK ({len(CHECKS)}/{len(CHECKS)})")
    return 0


if __name__ == "__main__":
    sys.exit(main())
