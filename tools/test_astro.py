#!/usr/bin/env python3
"""Check src/astro.h against PyEphem (a precise reference) for Porto.

    pip install ephem
    python3 tools/test_astro.py [first_year] [last_year]

Compiles tools/astro_dump.cpp with the computer's C++ compiler, then compares
the Moon's longitude, phase, zodiac sign and rise/set times day by day.
"""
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
        rows = subprocess.run([exe, *years], check=True, capture_output=True, text=True).stdout.split("\n")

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


if __name__ == "__main__":
    main()
