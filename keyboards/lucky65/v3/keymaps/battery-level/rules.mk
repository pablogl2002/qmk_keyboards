# Use custom WS2812 SPI driver — supports divisor 24 on WB32 BAUDR register.
# The upstream ws2812_spi.c only accepts power-of-2 divisors due to a
# STM32-centric #if chain, but WB32's BAUDR accepts any 16-bit integer.
WS2812_DRIVER = custom

# Debug console: `qmk console` shows [TX]/[RX] CH582F UART frames.
CONSOLE_ENABLE = yes
OPT_DEFS += -DWIRELESS_DEBUG

# RAW HID endpoint for tools/battery_query.py (battery status query).
# Shared EP is already enabled below, so RAW + CONSOLE coexist on the
# 3-endpoint WB32 USB interface.
RAW_ENABLE = yes

# QMK battery framework — wired to the CH582F battery percent via the
# custom driver in wireless/battery_custom.c. battery_init()/battery_task()
# are called automatically by quantum/keyboard.c when BATTERY_ENABLE=yes.
# With BATTERY_DRIVER=custom the driver source is NOT auto-added by
# common_features.mk (only adc/vendor are), so we add it to SRC below
# alongside the wireless driver it depends on (module.h / md_getp_bat()).
BATTERY_ENABLE = yes
BATTERY_DRIVER = custom

# WB32 has only 3 USB user endpoints. Sharing keyboard+mouse+extra on one
# endpoint frees room for RAW (VIA) + CONSOLE without dropping mouse/NKRO.
KEYBOARD_SHARED_EP = yes
SHARED_EP_ENABLE = yes

# -------------------------------------------------------------------
# CH582F wireless module (USB/BLE/2.4G tri-mode) over UART1.
# Inlined from keyboards/lucky65/v3/wireless/wireless.mk so that the
# keymap rules.mk does not depend on KEYBOARD_PATH (which is unset at
# keymap rules-parse time). Adjust WIRELESS_DIR if you move the driver.
# -------------------------------------------------------------------
WIRELESS_ENABLE ?= yes
WIRELESS_DIR := $(QMK_USERSPACE)/keyboards/$(KEYBOARD)/wireless

ifeq ($(strip $(WIRELESS_ENABLE)), yes)
    OPT_DEFS += -DWIRELESS_ENABLE -DNO_USB_STARTUP_CHECK

    UART_DRIVER_REQUIRED ?= yes
    WIRELESS_LPWR_STOP_ENABLE ?= yes

    VPATH += $(WIRELESS_DIR)

    SRC += \
        $(WIRELESS_DIR)/wireless.c \
        $(WIRELESS_DIR)/transport.c \
        $(WIRELESS_DIR)/lowpower.c \
        $(WIRELESS_DIR)/md_raw.c \
        $(WIRELESS_DIR)/smsg.c \
        $(WIRELESS_DIR)/module.c \
        $(WIRELESS_DIR)/battery_custom.c \
        $(WIRELESS_DIR)/retarget_suspend.c

    ifeq ($(strip $(WIRELESS_LPWR_STOP_ENABLE)), yes)
        OPT_DEFS += -DWIRELESS_LPWR_STOP_ENABLE
        SRC += $(WIRELESS_DIR)/lpwr_wb32.c
    else ifeq ($(strip $(ENTRY_STOP_MODE_ENABLE)), yes)
        OPT_DEFS += -DENTRY_STOP_MODE
        SRC += $(WIRELESS_DIR)/lp_sleep.c
    endif
endif