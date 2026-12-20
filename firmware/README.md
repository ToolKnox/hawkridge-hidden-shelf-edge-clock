# Hidden Shelf Edge LED Clock - firmware

Firmware written by Hawkridge, not by the original designer. Compile- and unit-tested; not yet run on a physical build.

Arduino sketch for an Arduino Nano (ATmega328P) that drives the 207-LED clock face and the 12 downlights, keeps time
with a DS3231 module and dims the digits with a light sensor module. MIT licence (see `LICENSE`).

## What it does

- All LEDs are switched off first thing at power-up; the time appears within about a second.
- 12-hour display: hours 13-23 show as 1-11, no leading zero, minutes always two digits. The hour after midnight shows
  as 12 (set `MIDNIGHT_SHOWS_ZERO 1` in `config.h` to show 0 instead).
- Minutes red, hours green (`COLOUR_MINUTES`, `COLOUR_HOURS` in `config.h`, 0xRRGGBB hex).
- Downlights white at a fixed brightness of 50/255, not affected by the light sensor (`DOWNLIGHTS_ENABLED`,
  `COLOUR_DOWNLIGHTS`, `DOWNLIGHT_BRIGHTNESS`).
- Auto-dimming of the clock face: the light sensor is read every 250 ms and averaged over the last 12 readings
  (3 s). A bright room gives full face brightness 200/255, a dark room the minimum of 1/255; the value always stays in
  that range and changes in small steps.
- The clock chip is read every 250 ms, so a new minute shows within a second. The face is redrawn at least once a
  second.
- Current cap: before each update the LED current is estimated (20 mA per colour channel at full value, 1 mA idle per
  LED). If it would exceed `POWER_LIMIT_MA` (3000 mA, for the 5 V 4 A adapter in the Bill of Material) the face is
  dimmed until it fits. The default colours stay at about 1.85 A in the worst case (10:08); the cap matters if you change the
  colours to white.
- No time: if the DS3231 does not answer, or reports that it lost its time (flat or missing coin cell), the three
  full digits show a dim blinking middle bar (`- - -`) and the reason is printed on the serial console. The clock never
  shows made-up digits.
- No automatic daylight-saving change: send `T` again after the clocks change.

## Pins (Arduino Nano)

| Pin | Connection |
|---|---|
| D6 | 470 ohm resistor, then DIN of clock-face strip 1 (207 LEDs, 23 strips of 9) |
| D5 | 470 ohm resistor, then DIN of downlight 1 (12 LEDs) |
| A4 | DS3231 SDA (I2C address 0x68) |
| A5 | DS3231 SCL |
| A0 | light sensor module AO |
| 5V, GND | + and - terminal strips |

## Libraries

Install from Sketch > Include Library > Manage Libraries in the Arduino IDE:

- **Adafruit NeoPixel** by Adafruit (tested with 1.16.0; LGPL-3.0).

The DS3231 is read directly over I2C with the built-in Wire library, so no RTC library is needed.

## Flashing

1. Arduino IDE 2.x: open `hidden_shelf_clock/hidden_shelf_clock.ino`.
2. Tools > Board > Arduino AVR Boards > Arduino Nano, Processor ATmega328P, and the Nano's port. Upload.
3. If the upload stops with a sync error, choose Processor "ATmega328P (Old Bootloader)" and upload again.

With arduino-cli:

```
arduino-cli core install arduino:avr@1.8.8
arduino-cli lib install "Adafruit NeoPixel@1.16.0"
arduino-cli compile --fqbn arduino:avr:nano:cpu=atmega328 hidden_shelf_clock
arduino-cli upload -p <port> --fqbn arduino:avr:nano:cpu=atmega328 hidden_shelf_clock
```

Use `arduino:avr:nano:cpu=atmega328old` for clones with the old bootloader. Sketch size with core 1.8.8: 12766 bytes
flash, 593 bytes static RAM plus 657 bytes of LED buffers allocated at start-up.

Never feed the Nano from USB while its 5V pin is also on the + terminal strip with the adapter plugged in: loosen the
Nano 5V wire first (see the build guide).

## Serial console

9600 baud, line ending Newline (or Both NL & CR). With "No line ending" a command runs after a 1 s pause. Commands are
not case sensitive.

| Command | Action |
|---|---|
| `T YYYY-MM-DD HH:MM:SS` | Set the clock, 24-hour time, e.g. `T 2026-12-20 14:30:00`. Answers `OK` and the time read back. The date must be real (2000-2099). |
| `S` | Status: time, raw and averaged light reading, brightness, estimated LED current. |
| `TEST` | Lights clock strips 1-23 one after another in chain order (300 ms each, dim white), then downlights 1-12, then returns to the clock. |
| `?` | Command list. |

The LED update pauses while a line is arriving, because sending data to 207 LEDs blocks the serial port for about
6 ms. If an answer is `ERR` or the command list, just send the line again.

## Tests

`host-tests/` holds unit tests for the logic in `hidden_shelf_clock/clock_logic.h` (digit patterns, LED ranges,
12-hour conversion, light-to-brightness map with clamping, averaging, current cap, TEST sequence, DS3231 register
encoding, serial command parsing). Run them on a PC with `make -C firmware/host-tests`. `.github/workflows/firmware.yml`
runs the tests and compiles both Nano variants on every change.
