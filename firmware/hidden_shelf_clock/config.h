// Hidden Shelf Edge LED Clock - user settings.
// Firmware written by Hawkridge (MIT licence, see ../LICENSE). Change values here, then upload again.
#pragma once

// ---- Pins (Arduino Nano) -------------------------------------------------------------------------------------
// Clock face data: Nano D6 -> 470 ohm -> DIN of clock strip 1.
#define PIN_FACE_DATA 6
// Downlight data: Nano D5 -> 470 ohm -> DIN of downlight 1.
#define PIN_DOWN_DATA 5
// Light sensor module AO (analog output) -> A0. The DS3231 uses the I2C pins A4 (SDA) and A5 (SCL).
#define PIN_LIGHT_SENSOR A0

// ---- Colours ---------------------------------------------------------------------------------------------------
// Colours are 0xRRGGBB hex: two hex digits each for red, green and blue, 00 = off, FF = full.
// 0x800000 is half-strength red, 0x008000 half-strength green, 0xFFFFFF white.
#define COLOUR_MINUTES 0x800000UL
#define COLOUR_HOURS 0x008000UL

// ---- Downlights ------------------------------------------------------------------------------------------------
// 1 = downlights on, 0 = downlights always off.
#define DOWNLIGHTS_ENABLED 1
#define COLOUR_DOWNLIGHTS 0xFFFFFFUL
// Fixed downlight brightness 0..255 (not changed by the light sensor).
#define DOWNLIGHT_BRIGHTNESS 50

// ---- Time display ----------------------------------------------------------------------------------------------
// 0 = the hour after midnight shows as 12 (12:05). 1 = it shows as 0 (0:05), like the original clock.
#define MIDNIGHT_SHOWS_ZERO 0

// ---- Power -----------------------------------------------------------------------------------------------------
// Estimated LED current limit in mA. 3000 suits the 5 V 4 A adapter in the Bill of Material.
// The clock face is dimmed automatically when the estimate would go above it.
#define POWER_LIMIT_MA 3000
