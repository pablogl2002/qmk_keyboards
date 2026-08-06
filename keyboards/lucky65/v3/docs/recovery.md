# Weikav Lucky65 V3 — Guia de Recuperacion de DFU / Bootloader

> La mecanica compartida del bootloader WB32 (magic en SRAM, ROM en
> `0x1FFFE000`, el herramienta `wb32-dfu-updater_cli`, la trampa de combinar
> `-D` y `-R`, reglas udev) esta documentada en
> [`../../../docs/wb32-dfu.md`](../../../docs/wb32-dfu.md). Esta guia cubre el
> procedimiento especifico del Lucky65 V3: el firmware de fabrica bloquea los
> metodos estandar y hay que inyectar `QK_BOOT` por VIA dynamic keymap.

## El problema

El teclado Weikav Lucky65 V3 (MCU: WB32FQ95, bootloader: wb32-dfu) **no tiene boton fisico de reset**.
Si el firmware impide el acceso al bootloader por los metodos habituales (Bootmagic, QK_BOOT, comando VIA),
parece imposible flashear sin un programador SWD. Esta guia documenta como resolverlo **sin hardware adicional**.

## Teclado

| Campo | Valor |
|-------|-------|
| Modelo | Weikav Lucky65 V3 |
| MCU | WB32FQ95 (Westberry, ARM Cortex-M0+) |
| Bootloader | wb32-dfu (direccion `0x1FFFE000`) |
| Flash | 256 KB en `0x08000000` |
| SRAM | 36 KB en `0x20000000` |
| VID:PID (app) | `342D:E407` |
| VID:PID (DFU) | `342D:DFA0` — "Westberry Tech. WB Device in DFU Mode" |
| Matriz | 5 filas x 15 columnas, ROW2COL |
| Interfaz VIA | Usage Page `0xFF60`, Usage `0x61` |

## Por que los metodos estandar fallan

### 1. Comando VIA `id_bootloader_jump` (0x0B) — NO soportado

El firmware de fabrica responde a `id_get_protocol_version` (0x01) pero devuelve `id_unhandled` (0xFF)
para `id_bootloader_jump` (0x0B). Esto se confirma enviando el comando por HID:

```bash
hidapitester \
  --vidpid 342D/E407 \
  --usagePage 0xFF60 \
  --usage 0x61 \
  --open \
  --length 33 \
  --send-output 0,0x0B,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0 \
  --read-input-report 0
# Respuesta: 00 FF ... = id_unhandled
```

> **Nota critica:** usar `--send-output`, NO `--send-feature`.
> El teclado tiene endpoint OUT (EP 1 OUT `0x01`) pero **no define feature reports**.
> `--send-feature` produce `ioctl (SFEATURE): Broken pipe`.

### 2. Bootmagic (mantener Esc al conectar) — No funciona

El firmware de fabrica parece no tener Bootmagic activado, o usa una posicion de matriz distinta a (0,0).

### 3. WB32 no tiene pin BOOT0 fisico

A diferencia de STM32, el WB32FQ95 **no tiene pin BOOT0**. La entrada al bootloader es 100% por software:

1. El firmware escribe `0xDEADBEEF` en los ultimos 4 bytes de SRAM (`__ram0_end__ - 4`)
2. Ejecuta `NVIC_SystemReset()`
3. En el arranque, `enter_bootloader_mode_if_requested()` comprueba la magic value
4. Si coincide, salta a `0x1FFFE000` (WB32 IAP / DFU mode)

Si el firmware no llama `bootloader_jump()`, no hay forma hardware de forzarlo (sin SWD).

### 4. Combinaciones de teclas (Fn+Esc, Fn+B, etc.) — No funcionan

Si QK_BOOT no esta mapeado a ninguna tecla en el keymap, ninguna combinacion lo activara.

---

## La solucion: inyectar QK_BOOT via VIA dynamic keymap

### Descubrimiento clave

Aunque el firmware de fabrica NO soporta `id_bootloader_jump` (0x0B), **SI soporta** comandos de edicion
de keymap dinamico:

| Comando | ID | Funciona? |
|---------|----|-----------|
| `id_get_protocol_version` | 0x01 | Si |
| `id_dynamic_keymap_get_keycode` | 0x04 | Si |
| `id_dynamic_keymap_set_keycode` | 0x05 | Si |
| `id_dynamic_keymap_reset` | 0x06 | Si |
| Macros y capas | 0x0C-0x14 | Si |
| `id_bootloader_jump` | 0x0B | **NO** |

Esto permite **escribir el keycode `QK_BOOT` (`0x7C00`) en cualquier posicion del keymap via HID**,
y luego pulsar esa tecla fisica para ejecutar `bootloader_jump()`.

### Codigo del mecanismo (referencia)

En QMK, al pulsar QK_BOOT:
```c
// quantum/quantum.c
case QK_BOOTLOADER:  // 0x7C00
    reset_keyboard();  // → bootloader_jump()
    return false;
```

```c
// platforms/chibios/bootloaders/wb32_dfu.c
void bootloader_jump(void) {
    *MAGIC_ADDR = 0xDEADBEEF;  // escribir magic en SRAM
    NVIC_SystemReset();         // reset del MCU
}

void enter_bootloader_mode_if_requested(void) {
    if (*MAGIC_ADDR == 0xDEADBEEF) {
        *MAGIC_ADDR = 0;
        __set_MSP(*(uint32_t *)0x1FFFE000);  // stack del bootloader
        // saltar a 0x1FFFE004 (reset vector del bootloader)
        ((void(*)(void))(*(uint32_t *)(0x1FFFE000 + 4)))();
    }
}
```

---

## Procedimiento paso a paso

### Prerequisitos

```bash
# Instalar hidapitester
pip install hidapitester

# Tener el binario wb32-dfu-updater_cli compilado
# (https://github.com/WestberryTech/wb32-dfu-updater)
ls ~/Clone/wb32-dfu-updater/bin/Linux_64_Debug/wb32-dfu-updater_cli
```

### Paso 1: Verificar comunicacion VIA

```bash
# Probar que el teclado responde (protocol version = 13)
hidapitester \
  --vidpid 342D/E407 \
  --usagePage 0xFF60 \
  --usage 0x61 \
  --open \
  --length 33 \
  --send-output 0,0x01,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0 \
  --read-input-report 0
# Esperado: 00 01 00 0D ...  (byte 3 = 0x0D = version 13)
```

### Paso 2: Inyectar QK_BOOT en TODAS las teclas

```bash
python3 << 'PYEOF'
import subprocess, time

def via_set_keycode(layer, row, col, kc_hi, kc_lo):
    data = ",".join(["0"] * 32)
    subprocess.run([
        "hidapitester", "--vidpid", "342D/E407",
        "--usagePage", "0xFF60", "--usage", "0x61",
        "--open", "--length", "33",
        "--send-output", f"0,0x05,{layer},{row},{col},{kc_hi},{kc_lo},{data}"
    ], capture_output=True, timeout=5)
    time.sleep(0.03)

# QK_BOOT = 0x7C00 → hi=0x7C, lo=0x00
# Matriz 5x15 = 75 posiciones
for row in range(5):
    for col in range(15):
        via_set_keycode(0, row, col, 0x7C, 0x00)
    print(f"  Fila {row}: done ({(row+1)*15}/75)")

print("\n>>> Pulsar CUALQUIER tecla. El teclado entrara en DFU mode.")
PYEOF
```

### Paso 3: Pulsar una tecla y verificar DFU

```bash
# Monitorear la aparicion del dispositivo DFU
watch -n 0.5 'lsusb | grep 342d'

# Cuando aparezca esto, DFU mode activo:
# Bus 003 Device 049: ID 342d:dfa0 Westberry Tech. WB Device in DFU Mode
```

### Paso 4: Flashear el firmware

```bash
# IMPORTANTE: conectar el teclado DIRECTO a un puerto USB de la placa base (sin hubs)
# El flag -t (toolbox mode) desactiva la proteccion de lectura

sudo ~/Clone/wb32-dfu-updater/bin/Linux_64_Debug/wb32-dfu-updater_cli -t -D original_firmware.bin
sudo ~/Clone/wb32-dfu-updater/bin/Linux_64_Debug/wb32-dfu-updater_cli -R

# -t : toolbox mode (disable read protection) — NECESARIO
# -D : descargar (flashear) el .bin
# -R : reset del dispositivo (comando SEPARADO, despues del -D)
# IMPORTANTE: No combinar -D y -R en un solo comando. El flag -R
# sobreescribe el modo (mode = MODE_RESET) y el firmware nunca se
# escribe. Ejecutar primero -D, esperar "Download completed!", y
# luego -R para salir de DFU mode.
```

**Sin `-t` da error:** `DFU_CMD_READ command failed! (error code: 0x01)`

### Paso 5: Verificar

```bash
# Despues del reset, el teclado vuelve a modo normal
lsusb | grep 342d
# Bus 003 Device 0XX: ID 342d:e407 Weikav Lucky65 V3
```

---

## Solucion de problemas

### `Broken pipe` con hidapitester

| Causa | Solucion |
|-------|----------|
| Usando `--send-feature` | Cambiar a `--send-output` |
| Permisos | `chmod 666 /dev/hidrawN` o udev rule |

El teclado tiene endpoint OUT (EP 1 OUT) pero **no soporta feature reports**.
`--send-feature` → STALL → `Broken pipe`.

### `DFU_CMD_READ command failed! (error code: 0x01)` al flashear

| Causa | Solucion |
|-------|----------|
| Proteccion de lectura activa | Usar flag `-t` (toolbox mode) |
| Hubs USB intermedios | Conectar directo a la placa base |
| Binario desactualizado | Recompilar desde GitHub |

### El teclado no entra en DFU despues de inyectar QK_BOOT

1. Verificar que la inyeccion funciono leyendo el keycode:
   ```bash
   hidapitester --vidpid 342D/E407 --usagePage 0xFF60 --usage 0x61 \
     --open --length 33 \
     --send-output 0,0x04,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0 \
     --read-input-report 0
   # Byte 5-6 debe ser 7C 00
   ```

2. Probar pulsando diferentes teclas fisicas (la matriz puede estar desordenada)

3. Si NINGUNA tecla funciona, el firmware puede no tener el handler de quantum keycodes.
   En ese caso, queda SWD como unica opcion.

### Mapa de comandos VIA del firmware de fabrica

Para verificar que comandos soporta el firmware actual:

```bash
python3 << 'PYEOF'
import subprocess, time

def via_cmd(cmd):
    data = ",".join(["0"] * 32)
    result = subprocess.run([
        "hidapitester", "--vidpid", "342D/E407",
        "--usagePage", "0xFF60", "--usage", "0x61",
        "--open", "--length", "33",
        "--send-output", f"0,0x{cmd:02X},{data}",
        "--read-input-report", "0"
    ], capture_output=True, text=True, timeout=5)
    lines = result.stdout.split('\n')
    for i, line in enumerate(lines):
        if 'read 33 bytes' in line.lower() and i+1 < len(lines):
            parts = lines[i+1].strip().split()
            if len(parts) >= 2:
                return int(parts[1], 16)
    return None

for cmd in range(1, 32):
    resp = via_cmd(cmd)
    time.sleep(0.1)
    status = f"0x{resp:02X}" if resp is not None else "no response"
    print(f"cmd 0x{cmd:02X} → {status}{'  OK' if resp == cmd else ''}")
PYEOF
```

> **Nota:** hidapitester tiene un lag de 1 comando en la respuesta cuando se envian rapidamente.
> La respuesta de cmd N aparece al leer despues de cmd N+1.

---

## Arquitectura tecnica

### Endpoints USB del teclado (modo aplicacion)

```
Interface 0: Boot Keyboard (HID)
  EP 2 IN  (0x82) — Interrupt — 32 bytes — reporte de teclas

Interface 1: VIA/Raw HID (Vendor)
  EP 1 IN  (0x81) — Interrupt — 32 bytes — respuestas VIA (raw_hid_send)
  EP 1 OUT (0x01) — Interrupt — 32 bytes — comandos VIA (raw_hid_receive)
```

No hay feature reports. Los datos VIA se envian por el endpoint OUT.

### Formato del paquete VIA

```
Byte 0: Report ID (siempre 0x00)
Byte 1: Command ID
Byte 2+: Command data
Resto:  Padding (0x00)
Total: 33 bytes (1 report ID + 32 datos)
```

### Comandos VIA relevantes

| ID | Nombre | Datos |
|----|--------|-------|
| 0x01 | get_protocol_version | — |
| 0x04 | get_keycode | layer, row, col → keycode_hi, keycode_lo |
| 0x05 | set_keycode | layer, row, col, keycode_hi, keycode_lo |
| 0x0B | bootloader_jump | — (NO soportado en firmware de fabrica) |

### Keycodes utiles

| Keycode | Valor | Descripcion |
|---------|-------|-------------|
| KC_NO | 0x0000 | Sin accion |
| KC_A | 0x0004 | Letra A |
| KC_ESC | 0x0029 | Escape |
| QK_BOOT | 0x7C00 | Saltar al bootloader |

### Entrada al bootloader WB32

```
bootloader_jump()
    │
    ├─ *MAGIC_ADDR = 0xDEADBEEF     (SRAM, sobrevive a soft reset)
    ├─ PWR->GPREG0 = 0x4A379CEB     (backup register, opcional)
    └─ NVIC_SystemReset()
            │
            ▼
    enter_bootloader_mode_if_requested()
            │
            ├─ if (*MAGIC_ADDR == 0xDEADBEEF)
            ├─     jump to 0x1FFFE000  (WB32 IAP ROM bootloader)
            └─ else
                  normal boot
```

---

## Despues de flashear

El keymap queda con QK_BOOT en todas las posiciones (75/75). Al flashear firmware nuevo,
el keymap en EEPROM/flash externa se sobrescribe, por lo que **no es necesario restaurar manualmente**.

Si se flashea el mismo `original_firmware.bin`, el keymap por defecto se restaurara desde la flash.

Para flashear firmware custom de QMK:

```bash
# Compilar y flashear desde QMK
cd ~/qmk_firmware
qmk compile -kb weikav/lucky65v3 -km bryan
sudo ~/Clone/wb32-dfu-updater/bin/Linux_64_Debug/wb32-dfu-updater_cli -t \
  -D .build/weikav_lucky65v3_bryan.bin -R
```

---

## Resumen del flujo completo

```
Firmware con bootloader_jump deshabilitado
    │
    ├── 1.hidapitester --send-output: comunicar con VIA interface
    ├── 2.via set_keycode(0x7C00): inyectar QK_BOOT en keymap
    ├── 3.Pulsar tecla: QMK ejecuta reset_keyboard() → bootloader_jump()
    ├── 4.WB32 entra en DFU mode (VID:PID 342D:DFA0)
    └── 5.wb32-dfu-updater_cli -t -D firmware.bin && wb32-dfu-updater_cli -R: flashear y resetear
```

---

## Referencias

- QMK WB32 bootloader: `platforms/chibios/bootloaders/wb32_dfu.c`
- WB32 DFU updater: https://github.com/WestberryTech/wb32-dfu-updater
- Firmware custom Lucky65 V3: https://github.com/Jung1ePeng/lucky65v3
- QMK keyboard: `keyboards/weikav/lucky65v3/`
