# CH582F Wireless Module — UART Protocol (shared reference)

The WCH CH582F is a BLE 5.0 / 2.4 GHz wireless SoC used in tri-mode keyboards
(USB / Bluetooth / 2.4 GHz). The main MCU (WB32, STM32, …) handles the matrix
and USB HID; the CH582F handles BT/2.4G. They talk over a simple UART protocol.

This protocol is **not specific to any one keyboard**. It is used across
products from multiple manufacturers (GMMK, Akko, MonsGeek, Neo, Shortcut
Studio, Weikav, …). The wireless-module firmware is a WCH binary blob; the
keyboard manufacturer implements the host side on the main MCU.

## Per-keyboard notes

Each keyboard that uses this module keeps its own board-specific notes under
`keyboards/<name>/<rev>/docs/wireless.md`:

* UART pin assignment (which UART, which GPIO bank, AF) — **varies per board**
* Battery indicator LED behavior, poll cadence overrides, charge-detect pin
* Where each protocol piece lives in that keyboard's source tree

| Keyboard | Full protocol notes |
|---|---|
| Lucky65 V3 | [`keyboards/lucky65/v3/docs/wireless.md`](../keyboards/lucky65/v3/docs/wireless.md) |

(the Lucky65 V3 doc also contains the full byte-level protocol reference
below; future keyboards should link their own docs here and only repeat what
differs.)

## Protocol at a glance

* **Transport**: UART 115200 8N1, half-duplex (stop-and-wait, host speaks then
  waits for ACK). The module may send unsolicited frames (LED state,
  connection events, battery thresholds) at any time.
* **Frame**: `[CMD] [PAYLOAD…] [CHECKSUM]` — no SOF/length; the receiver
  identifies messages by command byte + fixed/command-dependent payload length.
* **ACK**: both sides send `0x61 0x0D 0x0A` after each valid message. The module
  retransmits up to 3× if the host doesn't ACK.
* **Checksum**: 8-bit sum of all preceding bytes (cmd + payload), low byte.

## Key commands

### Host → Module

| Cmd | Byte | Payload | Meaning |
|---|---|---|---|
| Keyboard 6KRO | `0xA1` | 8 | `[mods, reserved, k1..k6]` |
| NKRO | `0xA2` | 14 | NKRO bitmap |
| Consumer | `0xA3` | 2 | 16-bit consumer usage (LE) |
| System | `0xA4` | 1 | power/sleep/wake bitmask |
| Fn | `0xA5` | 1 | Fn state |
| Mouse | `0xA8` | 5 | `[btns, x, y, v, h]` (int8) |
| Dev name | `0xA9` | ≤18 | BLE name, length-prefixed |
| Mfr string | `0xAB` | ≤46 | dongle USB mfr string (ASCII <v48, UTF-16LE ≥v48) |
| Prod string | `0xAC` | ≤46 | dongle USB product string |
| VID/PID | `0xAD` | 4 | dongle `[VID_LO, VID_HI, PID_LO, PID_HI]` |
| Raw pass | `0x91` | 32 | opaque vendor HID passthrough |
| **Control** | `0xA6` | 1 sub | see sub-commands below |

`0xA6` sub-commands:

| Sub | Byte | Meaning |
|---|---|---|
| USB mode | `0x11` | switch to wired USB |
| 2.4G mode | `0x30` | switch to 2.4 GHz RF |
| BT1..BT5 | `0x31..0x35` | select BT slot |
| Pair | `0x51` | enter pair for currently-selected device (requires prior select) |
| Unpair | `0x52` | clear pairing for current device |
| Query battery | `0x53` | module replies `0x5C` |
| Sleep | `0x54` | immediate sleep (reserved) |
| BT sleep TO on/off | `0x55`/`0x56` | 30-min auto-sleep in BT |
| 2.4G sleep TO on/off | `0x57`/`0x58` | 30-min auto-sleep in 2.4G |
| Factory pair BT/2.4G | `0x62`/`0x63` | factory forced pairing |
| Charging start/stop/done | `0x64`/`0x65`/`0x66` | |
| Query FW version | `0x70` | module replies `0x5D` (some firmwares ACK but never emit `0x5D`) |

### Module → Host

| Cmd | Byte | Payload | Meaning |
|---|---|---|---|
| LED indicator | `0x5A` | 1 | HID LED state bitmask |
| Device status | `0x5B` | 1 sub | connection + battery-threshold events (see below) |
| Battery % | `0x5C` | 1 | 0–100 (mains sentinel = 0 while on USB) |
| FW version | `0x5D` | 1 | module firmware version (firmware-dependent) |
| Host state | `0x60` | 1 | `0x00` suspended, `0x01` resumed (2.4G) |
| Raw pass | `0x81` | 32 | opaque vendor HID passthrough |

`0x5B` sub-codes — connection: `0x31` pairing, `0x32` connected, `0x33`
disconnected, `0x35` paired-no-link, `0x36` rejected, `0x34` switching (not all
firmwares emit it). Battery threshold: `0x21` very-low, `0x22` first-read /
power-off, `0x23` normal. Hosts that only care about percent can ACK-and-discard
the `0x5B` battery sub-codes; the polled `0x5C` is authoritative.

### MAC address

The BLE/2.4G MAC is **factory-burned per chip** (from the UUID). There is no
UART command to set/query it. Only the BLE *name* (`0xA9`), USB *strings*
(`0xAB`/`0xAC`), and USB *VID/PID* (`0xAD`) are user-settable. Replacing the
wireless module breaks all existing bonds.

## Connection state machine

`MD_STATE_NONE(0) → PAIRING(1) → CONNECTED(2) ↔ DISCONNECTED(3) → REJECT(4)`.
Driven by incoming `0x5B`. HID reports are only sent in `CONNECTED`.

Device indices: USB=0, BT1..5=1..5, 2.4G=6.

## Flow control / queue

Host FIFO: 40 messages (`SMSG_NUM`), max 50 B payload (`SMSG_PAYLOAD_LEN`). ACK
timeout 10 ms (`MD_SNED_PKT_TIMEOUT`), 40 retries (`MD_SEND_PKT_RETRY`); after
that the message is dropped and the next is sent.

## Battery

Polled by host every 3000 ms (`WLS_INQUIRY_BAT_TIME`) while wireless; suppressed
if the queue is busy. Module does **not** unsolicitedly send `0x5C` — some
firmwares send unsolicited `0x5B 0x21/0x22/0x23` *threshold* notifications.
Mains sentinel: while on USB, the module replies `0x5C 00` (a sentinel, **not**
0%). Board-side host code typically tracks "last known good" to avoid bouncing
to 0. BT hosts can also read the live percent via the GATT Battery Service
(`0x180F`) exposed by the module firmware — that path needs no host-firmware
support.

## Sleep / wake

Inactivity timeout (default 300000 ms / `LPWR_TIMEOUT`) → disable RGB → enable
module sleep TO (`0x55` BT / `0x57` 2.4G) → configure EXTI wake sources
(matrix, UART RX, USB cable) → MCU stop. Wake reverses it and re-sends the
device-mode command. In 2.4G the dongle can signal suspend/resume as `0x60`.

## Reference implementation

[`emolitor/qmk_firmware`](https://github.com/emolitor/qmk_firmware) branch
`wireless-2.0` — `wireless/{module,smsg,wireless,lowpower,transport}.c` in the
shortcut keyboard tree. This repo's keyboards port those files into their own
`wireless/` subdir (see each keyboard's docs for the file map).