#!/usr/bin/env python3
"""Generate Lucky65 V3 keyboard.json layout + keymaps from the VIA JSON.

The VIA JSON layers are flat arrays of 75 entries (5 rows x 15 cols, row-major).
We map each entry to matrix [row, col] and emit:
  - keyboard.json 'layouts' (matrix -> physical x,y,w,h)
  - keymaps/default/keymap.c
  - keymaps/via/keymap.c

VIA CUSTOM(N) codes are mapped to the closest standard QMK keycodes.
"""
import json, os
from pathlib import Path
_ROOT = Path(__file__).resolve().parents[3]
_KB = os.environ.get("QMK_RE_KEYBOARD", "lucky65/v3")
_KB_DIR = _ROOT / "keyboards" / _KB
_LAYOUT = os.environ.get("QMK_RE_LAYOUT", "layout4")
VIA = json.load(open(_ROOT / "layouts" / _KB.replace("/", "_") / f"{_LAYOUT}.json"))
ROWS, COLS = 5, 15

# ---- Physical layout: (x, y, w, h) per matrix [row][col] for USED keys ----
# Standard 65% geometry; non-65 details (split space, knob) approximated.
# Keys marked None are unused (KC_NO) matrix positions -> omitted from LAYOUT.
# y in keyboard units; x in keyboard units.
L = [[None]*COLS for _ in range(ROWS)]
# Row 0 (number row): Esc 1..0 - = Bspc(2u) Del
x = 0.0
row0 = [(0,""),(1,""),(2,""),(3,""),(4,""),(5,""),(6,""),(7,""),(8,""),(9,""),(10,""),(11,""),(12,""),(13,"Bspc"),(14,"Del")]
cx = 0.0
for col, note in row0:
    w = 2.0 if note == "Bspc" else 1.0
    L[0][col] = (cx, 0.0, w, 1.0); cx += w
# Row 1: Tab(1.5) QWERTYUIOP[] \(1.5) Home
r1 = [0,1,2,3,4,5,6,7,8,9,10,11,12,13,14]
cx = 0.0
for i, col in enumerate(r1):
    if i == 0: w = 1.5
    elif col == 13: w = 1.5
    else: w = 1.0
    L[1][col] = (cx, 1.0, w, 1.0); cx += w
# Row 2: Caps(1.75) ASDFGHJKL;:'(1) \(1.25) Enter(1.25)? End. Use ANSI-ish.
cx = 0.0
for col in range(COLS):
    if col == 0: w = 1.75
    elif col == 12: w = 1.0     # extra backslash-ish
    elif col == 13: w = 1.5     # Enter
    else: w = 1.0
    L[2][col] = (cx, 2.0, w, 1.0); cx += w
# Row 3: LShift(1.75) [gap col1] ZXC... / RShift(1) Up Fn(1) Right? via: LSFT NO Z..// RSFT UP <(1)
# position [3,1] is NO (gap). RSFT at [3,12], UP [3,13], <> [3,14]
cx = 0.0
for col in range(COLS):
    if col == 0: w = 1.75
    elif col == 12: w = 1.0     # RShift
    elif col == 13: w = 1.0     # Up
    elif col == 14: w = 1.0     # <>
    else: w = 1.0
    L[3][col] = (cx, 3.0, w, 1.0); cx += w
# Row 4 (bottom): LCtrl LGui LAlt [gap3] Spc Spc [gap6] Spc Knob RAlt RAlt MO1 Left Down Right
cx = 0.0
for col in range(COLS):
    if col in (0,1,2): w = 1.25
    elif col == 3: continue                     # gap (NO)
    elif col in (4,5): w = 1.25                  # split space segments
    elif col == 6: continue                      # gap (NO)
    elif col == 7: w = 1.25                      # space segment
    elif col == 8: w = 1.0                       # knob push
    elif col in (9,10): w = 1.0
    elif col == 11: w = 1.0
    else: w = 1.0
    L[4][col] = (cx, 4.0, w, 1.0); cx += w

# Verify against VIA layer 0: a position is "used" if layer0 != KC_NO
used = [[False]*COLS for _ in range(ROWS)]
for i, kc in enumerate(VIA["layers"][0]):
    r, c = divmod(i, COLS)
    if kc != "KC_NO":
        used[r][c] = True

# Build layout entries
layout = []
for r in range(ROWS):
    for c in range(COLS):
        if used[r][c]:
            assert L[r][c] is not None, f"no coord for used [{r},{c}]"
            x,y,w,h = L[r][c]
            layout.append({"matrix":[r,c], "x":round(x,3), "y":round(y,3)})
            if w != 1.0: layout[-1]["w"] = w
            if h != 1.0: layout[-1]["h"] = h
        else:
            assert not used[r][c]

print(f"layout keys: {len(layout)}")

# ---- keymap keycode translation ----
# VIA custom code mapping (best-effort). CUSTOM(N) -> standard QMK.
CUSTOM_MAP = {
    0: "RGB_HUI",   1: "RGB_HUD",   2: "RGB_SAI",   3: "RGB_SAD",
    4: "RGB_VAI",   5: "RGB_VAD",   # used as RGB control on fn layer
    6: "RGB_SPD",   7: "RGB_TOG",   8: "RGB_SPI",   9: "RGB_MOD",
    10: "RGB_RMOD", 11: "EEP_RST",  12: "MAGIC_TOGGLE_GUI",
    19: "KC_MUTE",  20: "KC_VOLD",  21: "KC_VOLU",
}
VIA_TO_QMK = {
    "S(KC_COMM)": "KC_LT",  # shift comma = '<'
    "MAGIC_TOGGLE_GUI": "MAGIC_TOGGLE_GUI",
    "QK_CLEAR_EEPROM": "EE_CLR",
    "RESET": "QK_BOOT",
}

def translate(kc):
    if kc == "KC_TRNS": return "_______"
    if kc == "KC_NO": return "XXXXXXX"
    if kc in VIA_TO_QMK: return VIA_TO_QMK[kc]
    if kc.startswith("CUSTOM("):
        n = int(kc[len("CUSTOM("):-1])
        return CUSTOM_MAP.get(n, "KC_NO")
    return kc

# ---- emit keyboard.json ----
keyboard = {
    "keyboard_name": "Lucky65 V3",
    "manufacturer": "Lucky",
    "maintainer": "pegi",
    "url": "",
    "usb": {
        "vid": "0x342D",
        "pid": "0xE538",
        "device_version": "1.0.0",
        "suspend_wakeup_delay": 400,
    },
    "processor": "WB32FQ95",
    "bootloader": "wb32-dfu",
    "diode_direction": "COL2ROW",
    "matrix_pins": {
        "cols": ["C0","C1","C2","C3","A6","B10","B11","B12","B13","B14","A10","C6","C7","C8","C9"],
        "rows": ["A1","A2","A3","A4","C13"],
    },
    "encoder": {"rotary": [{"pin_a":"B7","pin_b":"B6"}]},
    "ws2812": {"pin": "B15"},
    "features": {
        "bootmagic": True,
        "extrakey": True,
        "mousekey": True,
        "nkro": True,
        "rgb_matrix": True,
        "encoder": True,
        "via": True,
    },
    "bootmagic": {"matrix": [0, 0]},
    "qmk": {"tap_keycode_delay": 10},
    "rgb_matrix": {
        "driver": "ws2812",
        "max_brightness": 180,
        "animations": {
            "breathing": True, "cycle_all": True, "cycle_left_right": True,
            "cycle_up_down": True, "rainbow_moving_chevron": True,
            "cycle_out_in": True, "dual_beacon": True, "rainbow_beacon": True,
            "raindrops": True, "typing_heatmap": True,
            "solid_reactive_simple": True, "solid_reactive_cross": True,
            "multisplash": True,
        },
        "layout": [{"matrix":[r,c], "x":int(x*16), "y":int(y*16), "flags":4}
                   for (r,c) in [(e["matrix"][0],e["matrix"][1]) for e in layout]
                   for (x,y) in [(next(p["x"] for p in layout if p["matrix"]==[r,c]),
                                  next(p["y"] for p in layout if p["matrix"]==[r,c]))]],
    },
    "layouts": {"LAYOUT": {"layout": layout}},
}

# Build the RGB layout more cleanly from `layout`
rgblayout = []
for e in layout:
    rgblayout.append({"matrix": e["matrix"], "x": int(e["x"]*16), "y": int(e["y"]*16), "flags": 4})
keyboard["rgb_matrix"]["layout"] = rgblayout

os.makedirs("keyboards/lucky65/v3", exist_ok=True)
json.dump(keyboard, open(_ROOT / "keyboards/lucky65/v3/keyboard.json","w"), indent=4)
print("wrote keyboards/lucky65/v3/keyboard.json")

# ---- emit keymaps ----
def emit_keymap(path, km_name, layers_layers):
    """layers_layers: list of layer index to include."""
    lines = []
    lines.append("/* Copyright 2024 pegi")
    lines.append(" * SPDX-License-Identifier: GPL-2.0-or-later")
    lines.append(" */")
    lines.append("")
    lines.append('#include QMK_KEYBOARD_H')
    lines.append("")
    # layer names
    n = len(layers_layers)
    for idx, li in enumerate(layers_layers):
        lines.append(f"// Layer {li}")
    lines.append(f"const uint16_t PROGMEM keymaps[{n}][MATRIX_ROWS][MATRIX_COLS] = {{")
    for newidx, li in enumerate(layers_layers):
        via_layer = VIA["layers"][li]
        lines.append(f"    [{newidx}] = LAYOUT(")
        # emit one row per physical row, only used positions, in layout order
        cells = []
        for r in range(ROWS):
            for c in range(COLS):
                if used[r][c]:
                    i = r*COLS + c
                    cells.append(translate(via_layer[i]))
        # wrap into rows of ~8
        for i in range(0, len(cells), 8):
            chunk = ", ".join(cells[i:i+8])
            sep = "," if i+8 < len(cells) else ""
            lines.append(f"        {chunk}{sep}")
        lines.append("    ),")
    lines.append("};")
    lines.append("")
    # encoder map
    lines.append("#ifdef ENCODER_MAP_ENABLE")
    lines.append(f"const uint16_t PROGMEM encoder_map[{n}][NUM_ENCODERS][NUM_DIRECTIONS] = {{")
    for newidx, li in enumerate(layers_layers):
        enc = VIA["encoders"][0][li]  # [["CW","CCW"]]
        cw = translate(enc[0]); ccw = translate(enc[1])
        lines.append(f"    [{newidx}] = {{ ENCODER_CCW_CW({ccw}, {cw}) }},")
    lines.append("};")
    lines.append("#endif")
    lines.append("")
    open(path,"w").write("\n".join(lines))
    print(f"wrote {path}")

# default keymap: just layer 0
os.makedirs(str(_ROOT / "keyboards/lucky65/v3/keymaps/default"), exist_ok=True)
emit_keymap(str(_ROOT / "keyboards/lucky65/v3/keymaps/default/keymap.c"), "default", [0,1])
# via keymap: all 5 layers
os.makedirs(str(_ROOT / "keyboards/lucky65/v3/keymaps/via"), exist_ok=True)
emit_keymap(str(_ROOT / "keyboards/lucky65/v3/keymaps/via/keymap.c"), "via", [0,1,2,3,4])
