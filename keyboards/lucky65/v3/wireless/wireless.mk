# CH582F wireless driver — vendored from emolitor/qmk_firmware (wireless-2.0)
# Source: keyboards/shortcut/wireless/  (Copyright 2024 Su, 2025 emolitor)
# Implements the WCH CH582F UART protocol for USB/BLE/2.4G tri-mode.

WIRELESS_ENABLE ?= yes
WIRELESS_DIR = $(KEYBOARD_PATH)/wireless

ifeq ($(strip $(WIRELESS_ENABLE)), yes)
    OPT_DEFS += -DWIRELESS_ENABLE -DNO_USB_STARTUP_CHECK

    OPT_DEFS += -include $(WIRELESS_DIR)/md_raw.h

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
        $(WIRELESS_DIR)/retarget_suspend.c

    ifeq ($(strip $(WIRELESS_LPWR_STOP_ENABLE)), yes)
        OPT_DEFS += -DWIRELESS_LPWR_STOP_ENABLE
        SRC += $(WIRELESS_DIR)/lpwr_wb32.c
    # Alternative low power implementation matching bridge75wireless lp_sleep.c
	else ifeq ($(strip $(ENTRY_STOP_MODE_ENABLE)), yes)
        OPT_DEFS += -DENTRY_STOP_MODE
        SRC += $(WIRELESS_DIR)/lp_sleep.c
    endif
endif
