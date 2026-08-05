#!/usr/bin/env python3
"""Query the Lucky65 V3 battery over RAW HID.

The battery-level keymap firmware implements a RAW HID command endpoint
(keyboards/lucky65/v3/keymaps/battery-level/keymap.c):

    request:  [0x30, 0, 0, ... (32 bytes total)]
    response: [0x30, percent, charging, transport, module_state, valid, 0, ...]

where:
    percent       battery_get_percent() 0-100. This is the *last known good*
                  level held by the firmware. The CH582F module replies
                  0x5C 00 while the keyboard is powered by USB mains, so the
                  live level is only reported while running on battery.
    charging      1 if on USB transport or the cable-detect pin reads high
    transport     0 NONE, 1 USB, 2 WIRELESS (matches transport.h)
    module_state  CH582F module state (0 NONE, 1 PAIRING, 2 CONNECTED,
                  3 DISCONNECTED, 4 REJECT)
    valid         1 once the module has delivered a real battery report,
                  0 = percent is the "on mains / not read yet" sentinel

While on USB the keyboard is on mains power, so the module cannot report a
live battery level — expect `charging` and `valid` to be 1/0 respectively,
with `percent` showing the last level seen on battery. To observe real
levels, run with `--poll` and unplug the USB cable (wireless mode) while
watching the onboard Fn-layer battery LEDs.

Usage:
    python3 tools/battery_query.py            # human-readable
    python3 tools/battery_query.py --json     # machine-readable
    python3 tools/battery_query.py --poll 1   # repeat every 1s

Requires the `hid` (hidapi) Python module and libhidapi-hidraw on the
system, plus read access to /dev/hidraw* (add your user to the `plugdev`
group or install the udev rule).

VID:PID = 342d:e538, usage page 0xFF60, usage 0x61 (QMK RAW HID defaults).
"""
from __future__ import annotations

import argparse
import json
import sys
import time

try:
    import hid
except ImportError:  # pragma: no cover
    sys.exit(
        "error: hidapi Python module not found.\n"
        "  pip install hidapi   (and libhidapi-hidraw via your package manager)"
    )

VID = 0x342D
PID = 0xE538
USAGE_PAGE = 0xFF60
USAGE_ID = 0x61
RAW_EPSIZE = 32

CMD_BATTERY = 0x30  # outside VIA (0x01-0x15) and v3.c encoder (0x20/0x21)

TRANSPORT_NAMES = {0: "NONE", 1: "USB", 2: "WIRELESS"}
STATE_NAMES = {
    0: "NONE",
    1: "PAIRING",
    2: "CONNECTED",
    3: "DISCONNECTED",
    4: "REJECT",
}


def find_raw_hid_path() -> str | None:
    """Return the hidraw path for the QMK RAW HID interface, if present."""
    matches = [i for i in hid.enumerate(VID, PID)]
    if not matches:
        return None
    # Prefer the interface that advertises the QMK RAW HID usage pair.
    for info in matches:
        if info.get("usage_page") == USAGE_PAGE and info.get("usage") == USAGE_ID:
            return info["path"]
    # Some hidapi backends report the vendor usage page differently.
    for info in matches:
        if info.get("usage_page") == USAGE_PAGE:
            return info["path"]
    return None


def open_device(exit_on_missing: bool = True) -> hid.Device:
    path = find_raw_hid_path()
    if path is None:
        msg = (
            f"no RAW HID interface for {VID:04X}:{PID:04X} "
            f"(usage page {USAGE_PAGE:#06x}).\n"
            f"  Is the keyboard plugged in and running the battery-level keymap "
            f"(RAW_ENABLE=yes)?"
        )
        if exit_on_missing:
            sys.exit(f"error: {msg}")
        raise FileNotFoundError(msg)
    dev = hid.Device(path=path)
    dev.nonblocking = False
    return dev


def query_once(dev: hid.Device) -> dict:
    """Send the battery command and read the response (32 bytes)."""
    req = bytearray(RAW_EPSIZE)
    req[0] = CMD_BATTERY
    # Linux hidraw prefixes the report number (0 for unnumbered reports);
    # write() must include it so the 32-byte payload arrives intact.
    dev.write(bytes([0x00]) + bytes(req))
    # The read may also be prefixed with the report number byte.
    resp = dev.read(RAW_EPSIZE + 1, 2000)
    if not resp:
        raise TimeoutError("no response from keyboard within 2000 ms")
    if len(resp) == RAW_EPSIZE + 1:
        resp = resp[1:]
    if len(resp) < 6:
        raise ValueError(f"response too short: {len(resp)} bytes")
    if resp[0] != CMD_BATTERY:
        if resp[0] == 0xFF:
            raise ValueError(
                "firmware answered VIA id_unhandled (0xFF) — the battery "
                "query endpoint is not implemented. Flash the battery-level "
                "keymap: qmk flash -kb lucky65/v3 -km battery-level"
            )
        raise ValueError(f"unexpected response command byte: {resp[0]:#04x}")
    return {
        "percent": resp[1],
        "charging": bool(resp[2]),
        "transport": resp[3],
        "module_state": resp[4],
        "valid": bool(resp[5]),
    }


def humanize(d: dict) -> str:
    tname = TRANSPORT_NAMES.get(d["transport"], str(d["transport"]))
    sname = STATE_NAMES.get(d["module_state"], str(d["module_state"]))
    if d["charging"]:
        if d["valid"]:
            level = f"{d['percent']:>3}% (last known)"
        else:
            level = "n/a (on mains)"
        return (f"battery: charging, level {level}  |  transport: {tname}  |  "
                f"module: {sname}")
    if d["valid"]:
        return (f"battery: {d['percent']:>3}%  |  discharging  |  "
                f"transport: {tname}  |  module: {sname}")
    return (f"battery: no reading yet  |  transport: {tname}  |  "
            f"module: {sname}")


def main() -> None:
    ap = argparse.ArgumentParser(
        description="Query Lucky65 V3 battery status over RAW HID"
    )
    ap.add_argument("--json", action="store_true",
                    help="emit machine-readable JSON instead of text")
    ap.add_argument("--poll", type=float, default=None, metavar="SECONDS",
                    help="repeat every SECONDS (Ctrl-C to stop; min 0.2)")
    args = ap.parse_args()

    if args.poll is not None and args.poll < 0.2:
        sys.exit("error: --poll must be >= 0.2")

    dev = open_device()
    try:
        if args.poll is None:
            d = query_once(dev)
            print(json.dumps(d) if args.json else humanize(d))
            return

        while True:
            try:
                dev = open_device(exit_on_missing=False)
            except FileNotFoundError as e:
                # Device absent (e.g. switched to BT / USB unplugged).
                if args.json:
                    print(json.dumps({"error": str(e)}), flush=True)
                else:
                    print(f"{time.strftime('%H:%M:%S')}  [disconnect] {e}; "
                          f"retrying...", flush=True)
                time.sleep(1.0)
                continue
            try:
                d = query_once(dev)
            except (hid.HIDException, TimeoutError, OSError) as e:
                try:
                    dev.close()
                except Exception:
                    pass
                if args.json:
                    print(json.dumps({"error": str(e)}), flush=True)
                else:
                    print(f"{time.strftime('%H:%M:%S')}  [disconnect] {e}; "
                          f"retrying...", flush=True)
                time.sleep(1.0)
                continue
            if args.json:
                print(json.dumps(d), flush=True)
            else:
                print(f"{time.strftime('%H:%M:%S')}  {humanize(d)}", flush=True)
            time.sleep(args.poll)
    except KeyboardInterrupt:
        pass
    finally:
        try:
            dev.close()
        except Exception:
            pass


if __name__ == "__main__":
    main()
