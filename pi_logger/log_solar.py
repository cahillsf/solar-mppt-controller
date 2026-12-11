#!/usr/bin/env python3
"""
Solar Telemetry CSV Logger (Raspberry Pi or Mac)

Reads newline-delimited JSON from the Arduino Uno:
  - Raspberry Pi UART (standalone solar mode): --port /dev/serial0 --baud 9600
  - Mac / Pi USB (dev mode):                   --port /dev/ttyACM0 --baud 115200

Requires: pip install pyserial
"""

import argparse
import csv
import datetime as dt
import json
import pathlib
import sys
import time

import serial

CSV_COLUMNS = [
    "timestamp",
    "bus_v",
    "current_ma",
    "power_mw",
    "lipo_v",
    "solar_good",
    "charging",
    "load_on",
    "wh_session",
]


def open_daily_csv(out_dir: pathlib.Path, today: str):
    out_dir.mkdir(parents=True, exist_ok=True)
    path = out_dir / f"solar_{today}.csv"
    is_new = not path.exists() or path.stat().st_size == 0
    fh = path.open("a", newline="", encoding="utf-8")
    writer = csv.DictWriter(fh, fieldnames=CSV_COLUMNS)
    if is_new:
        writer.writeheader()
        fh.flush()
    return fh, writer, path


def main() -> int:
    parser = argparse.ArgumentParser(description="Log Arduino solar telemetry to daily CSVs.")
    parser.add_argument("--port", default="/dev/serial0", help="Serial port (default: /dev/serial0)")
    parser.add_argument("--baud", type=int, default=9600, help="Baud rate (default: 9600)")
    parser.add_argument("--out-dir", default="logs", help="Output directory for daily CSVs")
    args = parser.parse_args()

    out_dir = pathlib.Path(args.out_dir)
    current_day = dt.date.today().isoformat()
    fh, writer, path = open_daily_csv(out_dir, current_day)
    print(f"Logging from {args.port} @ {args.baud} baud -> {path}", flush=True)

    wh_session = 0.0
    last_ts = None

    try:
        with serial.Serial(args.port, args.baud, timeout=5) as ser:
            while True:
                raw = ser.readline().decode("utf-8", errors="replace").strip()
                if not raw or not raw.startswith("{"):
                    continue

                try:
                    data = json.loads(raw)
                except json.JSONDecodeError:
                    continue

                if "error" in data:
                    print(f"[UNO ERROR] {data['error']}", file=sys.stderr, flush=True)
                    continue

                now = dt.datetime.now().astimezone()
                today = now.date().isoformat()
                if today != current_day:
                    fh.close()
                    current_day = today
                    wh_session = 0.0
                    fh, writer, path = open_daily_csv(out_dir, current_day)

                t_now = time.monotonic()
                if last_ts is not None:
                    dt_hours = (t_now - last_ts) / 3600.0
                    wh_session += (float(data.get("power_mw", 0.0)) / 1000.0) * dt_hours
                last_ts = t_now

                row = {
                    "timestamp": now.isoformat(timespec="seconds"),
                    "bus_v": data.get("bus_v"),
                    "current_ma": data.get("current_ma"),
                    "power_mw": data.get("power_mw"),
                    "lipo_v": data.get("lipo_v"),
                    "solar_good": data.get("solar_good"),
                    "charging": data.get("charging"),
                    "load_on": data.get("load_on"),
                    "wh_session": round(wh_session, 4),
                }
                writer.writerow(row)
                fh.flush()
                print(row, flush=True)
    except KeyboardInterrupt:
        print("\nStopped.", flush=True)
        return 0
    finally:
        fh.close()


if __name__ == "__main__":
    raise SystemExit(main())
