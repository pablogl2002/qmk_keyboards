#!/usr/bin/env python3
"""
Force the Lucky65 V3 keyboard into WB32 ROM DFU bootloader by sending the
VIA id_bootloader_jump (0x0B) command over raw HID.

This is the PRIMARY matrix-independent recovery path for a board that has no
physical reset pad. Only USB enumeration is required — the key matrix and
firmware application logic can be completely broken and this will still work.

Usage:
    # Normal — enter DFU
    python tools/enter_dfu.py

    # Verbose
    python tools/enter_dfu.py -v

Exit codes:
    0 — command sent successfully (device should reset to DFU momentarily)
    1 — device not found on any raw HID interface
    2 — write failed
"""

import argparse
import sys

VID = 0x342D
PID = 0xE538
RAW_USAGE_PAGE = 0xFF60
CMD_BOOTLOADER_JUMP = 0x0B  # id_bootloader_jump from via.h


def find_device():
    import hid

    devices = []
    for dev in hid.enumerate(VID, PID):
        usage_page = dev.get("usage_page")
        if usage_page == RAW_USAGE_PAGE:
            devices.append(dev)
    return devices


def send_command(dev, verbose: bool) -> bool:
    import hid

    try:
        d = hid.device()
        d.open_path(dev["path"])
    except Exception as e:
        if verbose:
            print(f"open failed: {e}", file=sys.stderr)
        return False

    # 32-byte raw HID report (no report ID prefix — QMK raw HID is unnumbered)
    report = bytes([CMD_BOOTLOADER_JUMP]) + b"\x00" * 31
    if verbose:
        print(f"sending {report.hex()} to {dev['path']}", file=sys.stderr)

    try:
        written = d.write(report)
        d.close()
        if verbose:
            print(f"wrote {written} bytes", file=sys.stderr)
        return written == 32
    except Exception as e:
        if verbose:
            print(f"write failed: {e}", file=sys.stderr)
        d.close()
        return False


def main():
    parser = argparse.ArgumentParser(
        description="Enter DFU bootloader on Lucky65 V3 via raw HID"
    )
    parser.add_argument(
        "-v", "--verbose", action="store_true", help="print debug info"
    )
    args = parser.parse_args()

    try:
        import hid
    except ImportError:
        print("error: Python hid module required (pip install hid)", file=sys.stderr)
        sys.exit(1)

    devices = find_device()
    if not devices:
        print(
            f"error: Lucky65 V3 (0x{VID:04X}:0x{PID:04X}) not found on raw HID",
            file=sys.stderr,
        )
        sys.exit(1)

    for dev in devices:
        if args.verbose:
            print(f"found raw HID: {dev['product_string']} path={dev['path']}", file=sys.stderr)
        if send_command(dev, args.verbose):
            if args.verbose:
                print("OK — bootloader jump command sent", file=sys.stderr)
            sys.exit(0)

    print("error: failed to send command to any raw HID interface", file=sys.stderr)
    sys.exit(2)


if __name__ == "__main__":
    main()
