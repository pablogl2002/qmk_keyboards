# Use custom WS2812 SPI driver — supports divisor 24 on WB32 BAUDR register.
# The upstream ws2812_spi.c only accepts power-of-2 divisors due to a
# STM32-centric #if chain, but WB32's BAUDR accepts any 16-bit integer.
WS2812_DRIVER = custom

# Debug console: `qmk console` prints the swept LED index on each tap.
CONSOLE_ENABLE = yes

# WB32 has only 3 USB user endpoints. Sharing keyboard+mouse+extra on one
# endpoint frees room for CONSOLE without dropping mouse/NKRO.
KEYBOARD_SHARED_EP = yes
SHARED_EP_ENABLE = yes
