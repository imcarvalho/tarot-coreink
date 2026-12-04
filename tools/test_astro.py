#!/usr/bin/env python3
"""Check src/astro.h against PyEphem (a precise reference) for Porto.

    pip install ephem
    python3 tools/test_astro.py [first_year] [last_year]

Compiles tools/astro_dump.cpp with the computer's C++ compiler, then compares
the Moon's longitude, phase, zodiac sign and rise/set times day by day.
"""
import math
import subprocess
import sys
import tempfile
from datetime import datetime, timedelta, timezone
from zoneinfo import ZoneInfo
from pathlib import Path

import ephem

ROOT = Path(__file__).resolve().parent.parent
LAT, LON = "41.1579", "-8.6291"
LISBON = ZoneInfo("Europe/Lisbon")


def main() -> None:
    years = sys.argv[1:3] or ["2026", "2027"]
    with tempfile.TemporaryDirectory() as tmp:
        exe = Path(tmp) / "astro_dump"
        subprocess.run(["c++", "-std=c++17", "-O2", "-o", exe, ROOT / "tools/astro_dump.cpp"], check=True)
        course = subprocess.run([exe, "course", *years], check=True, capture_output=True, text=True).stdout.split("\n")
        rows = subprocess.run([exe, "days", *years], check=True, capture_output=True, text=True).stdout.split("\n")

    obs = ephem.Observer()
    obs.lat, obs.lon, obs.elevation = LAT, LON, 0
    moon, sun = ephem.Moon(), ephem.Sun()
    max_lon = max_rs = 0.0
    sign_miss, phase_miss, rs_miss, n = [], [], [], 0

    for row in filter(None, rows):
        date, noon, lon, elong, illum, phase, sign, rise, set_ = row.split()
        noon = datetime.fromtimestamp(int(noon), timezone.utc)
        when = ephem.Date(noon)
        moon.compute(when, epoch=when)
        sun.compute(when, epoch=when)
        ref_lon = float(ephem.Ecliptic(moon, epoch=when).lon) * 180 / 3.141592653589793
        sun_lon = float(ephem.Ecliptic(sun, epoch=when).lon) * 180 / 3.141592653589793
        ref_el = (ref_lon - sun_lon) % 360
        dlon = abs((float(lon) - ref_lon + 180) % 360 - 180)
        max_lon = max(max_lon, dlon)
        if int(ref_lon // 30) % 12 != int(sign):
            sign_miss.append(f"{date} ref {ref_lon:.2f} ours {float(lon):.2f}")
        if int(((ref_el + 22.5) % 360) // 45) % 8 != int(phase):
            phase_miss.append(f"{date} ref elong {ref_el:.2f} ours {float(elong):.2f}")

        # Rise/set during the local day, as local clock minutes (like the firmware).
        y, m, d = map(int, date.split("-"))
        start = datetime(y, m, d, tzinfo=LISBON)
        end = start + timedelta(days=1)
        for name, ours, fn in (("rise", int(rise), obs.next_rising), ("set", int(set_), obs.next_setting)):
            obs.date = ephem.Date(start.astimezone(timezone.utc))
            t = fn(moon).datetime().replace(tzinfo=timezone.utc)
            local = t.astimezone(LISBON)
            ref = local.hour * 60 + local.minute if t < end.astimezone(timezone.utc) else -1
            if (ref < 0) != (ours < 0):
                # An event within a minute of midnight can land on either day.
                if not (ref in (-1, 0, 1439) and ours in (-1, 0, 1439)):
                    rs_miss.append(f"{date} {name} ref {ref} ours {ours}")
            elif ref >= 0:
                diff = abs(ref - ours)
                max_rs = max(max_rs, diff)
                if diff > 3:
                    rs_miss.append(f"{date} {name} ref {ref} ours {ours}")
        n += 1

    print(f"{n} days checked ({years[0]}-{years[-1]}), Porto")
    print(f"moon longitude: max error {max_lon:.3f} deg")
    print(f"rise/set: max error {max_rs:.0f} min")
    for label, items in (("sign", sign_miss), ("phase", phase_miss), ("rise/set", rs_miss)):
        print(f"{label} mismatches: {len(items)}")
        for it in items[:10]:
            print("   ", it)
    check_course(course)


BODIES = [ephem.Sun, ephem.Moon, ephem.Mercury, ephem.Venus, ephem.Mars, ephem.Jupiter,
          ephem.Saturn, ephem.Uranus, ephem.Neptune, ephem.Pluto]
NAMES = ["Sun", "Moon", "Mercury", "Venus", "Mars", "Jupiter", "Saturn", "Uranus", "Neptune", "Pluto"]
ASPECTS = [0, 60, 90, 120, 180, 240, 270, 300]


def lon_of(body_cls, t: float) -> float:
    """Geocentric ecliptic longitude of date, degrees; t = unix time."""
    d = ephem.Date(datetime.fromtimestamp(t, timezone.utc))
    b = body_cls()
    b.compute(d, epoch=d)
    return math.degrees(float(ephem.Ecliptic(b, epoch=d).lon))


def diff(a: float, b: float) -> float:
    return (a - b + 180) % 360 - 180


def bisect(f, t0: float, t1: float) -> float:
    while t1 - t0 > 20:
        mid = (t0 + t1) / 2
        if f(mid) < 0:
            t0 = mid
        else:
            t1 = mid
    return (t0 + t1) / 2


def ref_ingress(t: float, direction: int) -> float:
    lon = lon_of(ephem.Moon, t)
    target = (math.floor(lon / 30) + (1 if direction > 0 else 0)) * 30
    f = lambda x: diff(lon_of(ephem.Moon, x), target)
    x = t
    if direction > 0:
        while f(x + 3600) < 0:
            x += 3600
        return bisect(f, x, x + 3600)
    while f(x - 3600) >= 0:
        x -= 3600
    return bisect(f, x - 3600, x)


def ref_void(t: float, ingress: float) -> float:
    start = ref_ingress(t, -1)
    t1 = ingress
    lons1 = [lon_of(b, t1) for b in BODIES]
    while t1 > start:
        t0 = max(t1 - 3600, start)
        lons0 = [lon_of(b, t0) for b in BODIES]
        best = None
        for i, b in enumerate(BODIES):
            if i == 1:
                continue
            for a in ASPECTS:
                f0, f1 = diff(lons0[1] - lons0[i], a), diff(lons1[1] - lons1[i], a)
                if f0 < 0 <= f1 and f1 - f0 < 90:
                    hit = bisect(lambda x: diff(lon_of(ephem.Moon, x) - lon_of(b, x), a), t0, t1)
                    best = hit if best is None else max(best, hit)
        if best is not None:
            return best
        t1, lons1 = t0, lons0
    return start


def check_course(rows: list[str]) -> None:
    max_lon = [0.0] * 10
    rx_miss, ingress_err, void_err, lun_err, decan_miss, n = [], [], [], [], [], 0
    for row in filter(None, rows):
        v = row.split()
        t = int(v[0])
        lons = list(map(float, v[1:11]))
        rx, ingress, void, full, lun_t, lun_lon, ruler, card = (int(v[11]), int(v[12]), int(v[13]), int(v[14]),
                                                              int(v[15]), float(v[16]), int(v[17]), int(v[18]))
        for i, b in enumerate(BODIES):
            max_lon[i] = max(max_lon[i], abs(diff(lons[i], lon_of(b, t))))
        ref_rx = sum(1 << i for i in range(2, 10)
                     if diff(lon_of(BODIES[i], t + 43200), lon_of(BODIES[i], t - 43200)) < 0)
        if ref_rx != rx:
            rx_miss.append(f"{t} ref {ref_rx:b} ours {rx:b}")
        ref_in = ref_ingress(t, 1)
        ingress_err.append(abs(ref_in - ingress) / 60)
        void_err.append((abs(ref_void(t, ref_in) - void) / 60, t))
        d = ephem.Date(datetime.fromtimestamp(t, timezone.utc))
        nxt_new, nxt_full = ephem.next_new_moon(d), ephem.next_full_moon(d)
        ref_full = nxt_full < nxt_new
        ref_t = ephem.Date(min(nxt_new, nxt_full)).datetime().replace(tzinfo=timezone.utc).timestamp()
        lun_err.append(abs(ref_t - lun_t) / 60 if ref_full == bool(full) else 9999)
        sun = lon_of(ephem.Sun, t)
        dec = int(sun // 10) % 36
        ref_card = [22, 64, 50, 36][(dec // 3) % 4] + 1 + (dec // 3 % 3) * 3 + dec % 3
        if ref_card != card:
            decan_miss.append(f"{t} sun {sun:.3f} ref card {ref_card} ours {card}")
        n += 1
    print(f"\n{n} sky samples checked (every 29 h)")
    print("max longitude error (deg): " + ", ".join(f"{NAMES[i]} {max_lon[i]:.3f}" for i in range(10)))
    print(f"retrograde mismatches: {len(rx_miss)}", *rx_miss[:5], sep="\n    ")
    print(f"moon sign change: max error {max(ingress_err):.1f} min, mean {sum(ingress_err) / n:.1f}")
    ve = sorted(void_err, reverse=True)
    print(f"void of course start: max error {ve[0][0]:.1f} min, mean {sum(e for e, _ in ve) / n:.1f}; "
          f"over 15 min: {sum(1 for e, _ in ve if e > 15)}")
    print(f"next new/full moon: max error {max(lun_err):.1f} min, mean {sum(lun_err) / n:.1f}")
    print(f"decan card mismatches: {len(decan_miss)}", *decan_miss[:5], sep="\n    ")


if __name__ == "__main__":
    main()
