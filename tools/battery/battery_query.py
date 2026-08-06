#!/usr/bin/env python3
"""Query a keyboard's battery over RAW HID.

Generic host client for QMK keymaps that expose a battery-read RAW HID endpoint.
Currently only the Lucky65 V3 `my-lucky` keymap implements the endpoint, but
the VID/PID is configurable so future CH582F-based keyboards using the same
wireless stack can reuse this script.

The firmware endpoint (see e.g.
keyboards/lucky65/v3/keymaps/my-lucky/keymap.c):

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
    python3 tools/battery/battery_query.py                        # default keyboard (lucky65/v3)
    python3 tools/battery/battery_query.py --keyboard lucky65/v3   # explicit
    python3 tools/battery/battery_query.py --json                   # machine-readable
    python3 tools/battery/battery_query.py --poll 1                # repeat every 1s

Requires the `hid` (hidapi) Python module and libhidapi-hidraw on the
system, plus read access to /dev/hidraw* (add your user to the `plugdev`
group or install the udev rule).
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

# Per-keyboard RAW HID addressing. Add an entry here when a new keyboard's
# keymap reuses the 0x30 battery endpoint. Usage page/usage follow the
# QMK RAW HID defaults (0xFF60 / 0x61). The Lucky65 V3 ships a `my-lucky`
# keymap with the endpoint; pass --keyboard lucky65/v3 (the default) to
# query it.
KEYBOARDS = {
    "lucky65/v3": {"vid": 0x342D, "pid": 0xE538, "name": "Lucky65 V3"},
}
DEFAULT_KEYBOARD = "lucky65/v3"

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


def find_raw_hid_path(vid: int, pid: int) -> str | None:
    """Return the hidraw path for the QMK RAW HID interface, if present."""
    matches = [i for i in hid.enumerate(vid, pid)]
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


def open_device(vid: int, pid: int, exit_on_missing: bool = True) -> hid.Device:
    path = find_raw_hid_path(vid, pid)
    if path is None:
        msg = (
            f"no RAW HID interface for {vid:04X}:{pid:04X} "
            f"(usage page {USAGE_PAGE:#06x}).\n"
            f"  Is the keyboard plugged in and running a keymap with the "
            f"battery 0x30 endpoint (RAW_ENABLE=yes)?"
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
                "query endpoint is not implemented. Flash a keymap that "
                "enables RAW HID and the 0x30 battery reply "
                "(qmk flash -kb <keyboard> -km <keymap>)."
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
        description="Query keyboard battery status over RAW HID"
    )
    ap.add_argument("--keyboard", default=DEFAULT_KEYBOARD,
                    choices=sorted(KEYBOARDS),
                    help=f"keyboard to query (default: {DEFAULT_KEYBOARD})")
    ap.add_argument("--json", action="store_true",
                    help="emit machine-readable JSON instead of text")
    ap.add_argument("--poll", type=float, default=None, metavar="SECONDS",
                    help="repeat every SECONDS (Ctrl-C to stop; min 0.2)")
    args = ap.parse_args()

    if args.poll is not None and args.poll < 0.2:
        sys.exit("error: --poll must be >= 0.2")

    kb = KEYBOARDS[args.keyboard]
    vid, pid = kb["vid"], kb["pid"]
    dev = open_device(vid, pid)
    try:
        if args.poll is None:
            d = query_once(dev)
            print(json.dumps(d) if args.json else humanize(d))
            return

        while True:
            try:
                dev = open_device(vid, pid, exit_on_missing=False)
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
