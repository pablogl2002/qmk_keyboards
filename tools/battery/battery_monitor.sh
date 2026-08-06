#!/usr/bin/env bash
#
# battery_monitor.sh - watch the Lucky65 V3 battery from the host.
#
# Two data sources, Bluetooth preferred when available:
#
#   1. Bluetooth    - while the keyboard is connected over BT, BlueZ exposes
#      the module's Battery Service (GATT 0x180f), giving the LIVE level so
#      the host can watch it decrease in real time (or climb while charging).
#
#   2. USB RAW HID  - fallback while the keyboard is on USB transport with no
#      BT link. The CH582F module reports the mains sentinel (0x5C 00) while
#      on USB mains, so the percentage shown here is the last-known-good level
#      and charging is a state; live battery growth is not observable from
#      this path.
#
# If neither source answers, the keyboard is unplugged and not connected.
#
set -u

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
QUERY="${SCRIPT_DIR}/battery_query.py"

KEYBOARD="lucky65/v3"
BT_NAME_PATTERN="Lucky65"

INTERVAL=2
CSV_FILE=""
NOTIFY_LEVEL=-1

prev_pct=""
last_state=""

usage() {
    cat <<EOF
Usage: $(basename "$0") [options]

Monitor a keyboard's battery. Reads the keyboard over USB RAW HID while on
USB transport, and over Bluetooth (BlueZ Battery Service) while wireless.
Default keyboard is lucky65/v3; pass --keyboard to target another (the
keyboard must be listed in battery_query.py's KEYBOARDS table).

Options:
  -k, --keyboard NAME      keyboard key in battery_query.py (default lucky65/v3)
  -b, --bt-name PATTERN    regex matching the BT device name (default "Lucky65")
  -i, --interval SECONDS   poll period (default 2)
  -c, --csv FILE           append one CSV row per sample to FILE
  -n, --notify LEVEL       warn when a real reading reaches LEVEL%
  -h, --help               show this help

Notes:
  * BT source is preferred: it reports the live module percentage (GATT
    Battery Service). USB RAW HID is used as a fallback and for charging
    state while on USB transport.
  * USB path: while charging on USB the module reports the mains sentinel, so
    the percentage does not increase there - charging is shown as a state.
  * Requires bluez (bluetoothctl) for the BT source.
EOF
}

parse_args() {
    while [ $# -gt 0 ]; do
        case "$1" in
            -k|--keyboard)  KEYBOARD="$2"; shift 2 ;;
            -b|--bt-name)   BT_NAME_PATTERN="$2"; shift 2 ;;
            -i|--interval)  INTERVAL="$2"; shift 2 ;;
            -c|--csv)       CSV_FILE="$2"; shift 2 ;;
            -n|--notify)    NOTIFY_LEVEL="$2"; shift 2 ;;
            -h|--help)      usage; exit 0 ;;
            *)              echo "unknown option: $1" >&2; usage >&2; exit 1 ;;
        esac
    done
}

ts() { date +%H:%M:%S; }

# Extract a field out of the single-line JSON emitted by battery_query.py.
jfield() { sed -n "s/.*\"$1\": \\([^,}]*\\).*/\\1/p"; }

# BlueZ / bluetoothctl colors stdout when it thinks it's a TTY; always strip.
strip_ansi() { sed -e 's/\x1b\[[0-9;]*m//g'; }

# First BT device whose name matches the pattern; prints its MAC (or nothing).
bt_device() {
    bluetoothctl devices 2>/dev/null | strip_ansi | awk -v pat="$1" '
        $0 ~ pat && $2 ~ /:/ { print $2; exit }'
}

# Battery percentage reported by BlueZ for a BT device, e.g. "0x62 (98) -> 98".
bt_percent() {
    bluetoothctl info "$1" 2>/dev/null | strip_ansi | \
        sed -n 's/.*Battery Percentage: [^(]*(\([0-9][0-9]*\)).*/\1/p' | head -1
}

# Trend arrow vs the previous reading from the same source.
trend_for() {
    local p="$1"
    if [ -n "$prev_pct" ]; then
        if [ "$p" -gt "$prev_pct" ] 2>/dev/null; then
            printf '  ^ +%s' "$((p - prev_pct))"
        elif [ "$p" -lt "$prev_pct" ] 2>/dev/null; then
            printf '  v -%s' "$((prev_pct - p))"
        fi
    fi
}

notify_check() {
    if [ "$NOTIFY_LEVEL" -ge 0 ] && [ -n "$pct" ] && \
        [ "$pct" -le "$NOTIFY_LEVEL" ] 2>/dev/null; then
        echo "$(ts)  !! battery at ${pct}% (threshold ${NOTIFY_LEVEL}%)" >&2
    fi
}

parse_args "$@"
echo "$(ts)  monitor started (interval ${INTERVAL}s, Ctrl-C to stop; BT pattern: ${BT_NAME_PATTERN})"

while :; do
    out="$("$QUERY" --keyboard "$KEYBOARD" --json 2>&1)" || true
    out="$(printf '%s\n' "$out" | sed -n '1p')"

    # --- gather raw data from both sources ---
    src="none"
    none_reason=""
    pct=""
    charging=""
    transport=""
    module_state=""
    valid=""

    usb_ok=0
    usb_pct=""
    usb_charging=""
    usb_transport=""
    usb_module=""
    if [ -n "$out" ] && ! printf '%s' "$out" | grep -q '"error"'; then
        usb_ok=1
        usb_pct="$(printf '%s' "$out" | jfield percent)"
        usb_charging="$(printf '%s' "$out" | jfield charging)"
        usb_transport="$(printf '%s' "$out" | jfield transport)"
        usb_module="$(printf '%s' "$out" | jfield module_state)"
        valid="$(printf '%s' "$out" | jfield valid)"
    fi

    mac="$(bt_device "$BT_NAME_PATTERN")"
    bt_pct=""
    if [ -n "$mac" ]; then
        bt_pct="$(bt_percent "$mac")"
    fi

    # --- pick the source (Bluetooth preferred: live module reading) ---
    if [ -n "$bt_pct" ]; then
        src="bt"
        pct="$bt_pct"
    elif [ "$usb_ok" = 1 ]; then
        src="usb"
        pct="$usb_pct"
        charging="$usb_charging"
        transport="$usb_transport"
        module_state="$usb_module"
    else
        if [ -n "$mac" ]; then
            none_reason="BT device ${mac} found but no battery report (not connected?)"
        else
            none_reason="no Lucky65 BT device found"
        fi
    fi

    # --- state transition: markers + reset trend baseline ---
    if [ "$src" != "$last_state" ]; then
        case "$src" in
            usb|bt)
                if [ -z "$last_state" ] || [ "$last_state" = "none" ]; then
                    echo "$(ts)  -- connected via $src --"
                else
                    echo "$(ts)  -- switched to $src --"
                fi
                ;;
            none)
                if [ -n "$last_state" ]; then
                    echo "$(ts)  -- disconnected (${none_reason:-no source}) --"
                fi
                ;;
        esac
        prev_pct=""
    fi

    # --- build + print the display line ---
    display=""
    if [ "$src" = "bt" ]; then
        display="bluetooth: battery ${pct}%$(trend_for "$pct")"
        notify_check
        prev_pct="$pct"
        if [ "$usb_ok" = 1 ] && [ "$usb_charging" = "true" ]; then
            display="$display  |  usb: charging"
        fi
    elif [ "$src" = "usb" ]; then
        tname="USB"
        [ "$transport" = "2" ] && tname="WIRELESS"
        [ "$transport" = "0" ] && tname="NONE"

        if [ "$charging" = "true" ]; then
            if [ -n "$pct" ] && [ "$pct" -gt 0 ] 2>/dev/null; then
                display="charging, level ${pct}% (last known)"
            else
                display="charging, level n/a (on mains)"
            fi
        elif [ "$valid" = "true" ]; then
            display="battery ${pct}%$(trend_for "$pct")"
            notify_check
            prev_pct="$pct"
        else
            display="battery: no reading yet"
        fi
        display="$display  |  transport: $tname  |  module: $module_state"
    fi
    [ -n "$display" ] && echo "$(ts)  $display"

    if [ -n "$CSV_FILE" ]; then
        printf "%s,%s,%s,%s,%s,%s,%s\n" \
            "$(date +%Y-%m-%dT%H:%M:%S)" "$pct" "$charging" \
            "$transport" "$module_state" "$valid" "$src" >> "$CSV_FILE"
    fi

    last_state="$src"
    sleep "$INTERVAL"
done
