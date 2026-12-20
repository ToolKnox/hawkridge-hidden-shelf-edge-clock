# Hidden Shelf Edge LED Clock with Arduino Nano

![Photo of the finished hidden shelf edge clock on a wall: twelve wood-look shelf cubbies whose white front edges light up as four large digits](images/cover.jpg)

A wall shelf of twelve printed cubbies that hides a giant digital clock in its front edges. When the clock is on, 207 WS2812B LEDs behind the white shelf fronts light up four seven-segment digits about 37 cm tall; 12 more LEDs downlight the shelves. A DS3231 real-time clock keeps the time when the power is off, and a small light sensor dims the digits when the room gets dark. An Arduino Nano runs it all from one 5 V plug-in adapter. The shelf grid is about 1120 x 390 mm on a wooden backboard.

Remix of [How to Build a Giant Hidden Shelf Edge Clock](https://www.instructables.com/How-to-Build-a-Giant-Hidden-Shelf-Edge-Clock/) by DIY Machines (Lewis), updated/refurbished for modern use. Print files unchanged.

## Install and build guide

The firmware the guide flashes is in `firmware/hidden_shelf_clock/` (written by Hawkridge, MIT licence, see `firmware/README.md`). It compiles for the Arduino Nano and passes its host unit tests in `firmware/host-tests/` (GitHub Actions runs both on every change), but it has not been run on a physical build by Hawkridge. The 9 print files are in `print-files/`. The files attached to the original Instructable (print files and the author's step photos and wiring diagrams) are in `source/upstream/`.

This is a wall shelf of twelve printed cubbies, six wide and two high, on a wooden backboard. Hidden in the front edges
of the shelves are 23 short WS2812B LED strips that form four seven-segment digits, each digit two cubbies tall
(about 37 cm). Twelve more single LEDs shine down into the cubbies. An Arduino Nano drives both LED chains, a DS3231
real-time clock module keeps the time when the power is off, and a light sensor module dims the digits when the room
gets dark. Everything runs from one 5 V 4 A plug-in adapter. The shelf grid is about 1120 x 390 mm and stands 100 mm
off the board.

Firmware written by Hawkridge, not by the original designer. Compile- and unit-tested; not yet run on a physical
build. The original code has no licence, so this firmware was written new from a description of what the clock does.
It is in the `firmware` folder of this repository (MIT licence).

### What you need

- The printed parts (section 2): about 3 kg of wood-fill PLA for the sleeves and about 1.3 kg of white PLA for the
  supports, LED mounts and the white front layers. Printing takes a few weeks: each sleeve is about 7 hours.
- Everything in the Bill of Material: Arduino Nano, a 5 m roll of WS2812B 60 LED/m, DS3231 module and a CR2032 cell,
  a 4-pin light sensor module, two 470 ohm resistors, a 1000 uF capacitor, the 5 V 4 A adapter with a barrel-jack
  screw-terminal adapter, two 5-position terminal strips, 22 AWG and 18 AWG wire, heat-shrink, 130 #6 x 5/8 in wood
  screws, Z-clip hangers, bumper pads and a cord cover.
- A backboard: a 1/2 in (12 mm) or 3/4 in (18 mm) plywood or MDF panel, at least 1130 x 400 mm. A 2 x 4 ft (610 x
  1220 mm) project panel from a hardware store is the easy choice (section 3).
- Tools: soldering iron, wire stripper, hot glue gun, multimeter, a drill with 3 mm and 8 mm bits, a screwdriver,
  scissors and a pencil.
- A computer with the Arduino IDE 2.x and a USB data cable that fits your Nano.

### 1. Install the software and flash the Nano

Flash the Nano first, on the bench, before it is wired into the shelf.

1. Install the Arduino IDE 2.x. Most Nano clones use a CH340 USB chip; Windows and macOS may need the CH340 driver
   from the chip maker before the board shows up as a port.
2. Download this repository (Code > Download ZIP), unzip it and open
   `firmware/hidden_shelf_clock/hidden_shelf_clock.ino`. Install the one library it needs, **Adafruit NeoPixel** by
   Adafruit, from Sketch > Include Library > Manage Libraries (`firmware/README.md` lists the tested version). The
   clock module is read with the built-in Wire library; no RTC library is needed.
3. Select Tools > Board > Arduino AVR Boards > Arduino Nano, Processor ATmega328P and the Nano's port. Click Upload.
   If the upload stops with a sync error, choose Processor "ATmega328P (Old Bootloader)" and upload again.
4. Open the Serial Monitor at 9600 baud. With nothing connected the sketch reports "Clock module not found"; that is
   expected at this point. Colours, downlight brightness, the midnight display (12 or 0) and the current limit are
   settings at the top of `config.h` in the same folder.

USB and the 5 V adapter must never both feed the Nano's 5 V pin. Whenever you plug in USB later (to set the time or
update the firmware), first loosen the Nano's red 5 V wire from the + terminal strip and tape its end (section 10).

### 2. Print the parts

All 9 print files come from the original design and are unchanged.

| Part | Qty | Colour | Notes |
|---|---|---|---|
| Core2.STL (core support) | 31 | any | 0.2 mm layers. Hidden in the finished shelf, so leftovers are fine. |
| Core4-Arduino.STL (electronics hub support) | 1 | any | Same settings. Goes in the top right corner. |
| LEDMount.STL | 23 | white | 0.3 mm layers. White reflects light and avoids a colour cast. |
| Sleeve1.STL (cut-outs on one side) | 9 | white + wood | Bottom row and outer sides. |
| Sleeve2.STL (one side + downlight hole) | 6 | white + wood | Top row. |
| Sleeve3.STL (cut-outs on both sides) | 10 | white + wood | Inner vertical positions. |
| Sleeve4.STL (both sides + downlight hole) | 6 | white + wood | Middle row. |
| Sleeve5.STL (electronics hub sleeve) | 1 | white + wood | Vent slots and a hole for the light sensor. |
| Template2.STL (drilling template) | 1 | any | Optional jig for the screw holes (section 4). |

Sleeves: print the first layers (the thin front face, about 1.7 mm) in white, then change to wood-fill PLA for the
rest. The thin white face is what lets the LED light through. Use a brim; 0.2 mm layers.

### 3. Cut and set out the backboard

The grid is six cells wide and two cells high. The support centre lines are 182.8 mm apart in both directions, so the
outer centre lines span 1096.8 x 365.6 mm and the sleeves add 12.5 mm on each side.

| Piece | Size | Notes |
|---|---|---|
| Backboard | 1220 x 610 mm (48 x 24 in) | 1/2 in or 3/4 in plywood or MDF. Gives about 50 mm side and 110 mm top and bottom borders. |
| Backboard, original size | 1380 x 600 mm | The designer's board: about 130 mm side and 105 mm top and bottom borders. |
| Backboard, minimum | 1130 x 400 mm | No visible border. |

Sand and finish the board before the supports go on. Then mark the centre lines with a pencil and a long straight
edge. For the 1220 x 610 mm board, with the grid centred:

| Centre lines | Distance from the edge (mm) |
|---|---|
| 7 vertical lines, from the left edge | 61.6, 244.4, 427.2, 610.0, 792.8, 975.6, 1158.4 |
| 3 horizontal lines, from the top edge | 122.2, 305.0, 487.8 |

For another board size, centre the 1096.8 x 365.6 mm grid on it the same way.

### 4. Mount the core supports

Every grid edge between two crossings gets one support: 6 x 3 = 18 horizontal and 7 x 2 = 14 vertical positions,
32 in total. The 31 Core2 supports go everywhere except the upper right vertical position, which is for the
electronics hub (section 5).

Each support sits on its centre line and stops 5.8 mm short of the crossing at each end. Its four countersunk screw
holes are 14.7, 59.3, 123.4 and 168.0 mm from the crossing it starts at.

Option A, with the template: screw the first support in place with #6 x 5/8 in flat head screws, square to the board
edge. Lower Template2 over it; its 3.4 mm holes show where the next three supports go. Drill 3 mm pilot holes about
12 mm deep through the template, remove it and fit those supports. Repeat cell by cell.

Option B, by measurement: mark the four hole positions on the centre lines from the distances above and drill 3 mm
pilot holes.

Horizontal supports have a notch for a downlight LED. Fit every horizontal support with the notch facing the bottom
of the clock. Check with a level after the first row; small errors add up over six cells.

### 5. The electronics hub support

Hold Core4-Arduino in the upper right vertical position and mark the rectangular opening in its base on the board.
Drill an 8 mm hole through the board inside that mark for the power lead, then screw the hub support down.

### 6. LED mounts

The clock face uses 23 of the 32 support positions: all 14 verticals, plus the top, middle and bottom horizontals
of cell columns 2, 4 and 6 (counted from the left). The 9 horizontals of columns 1, 3 and 5 stay without LEDs. Glue
one white LEDMount on the front edge of each of the 23 segment supports with hot glue.

Segment positions, counted from the right as the strips are chained:

| Digit | Cell column (from the left) | Segments |
|---|---|---|
| Minute units | 6 | all 7 edges of the cell pair: upper right, top, upper left, middle, lower right, bottom, lower left |
| Minute tens | 4 | the same 7 edges |
| Hour units | 2 | the same 7 edges |
| Hour tens ("1") | left edge of column 1 | upper and lower left verticals only |

### 7. Prepare the LED strips and wires

1. Cut 23 strips of 9 LEDs from the roll. Cut across the middle of the copper pads, never through an LED; the first
   cut removes the plug at the start of the roll. Keep the rest of the roll for the 12 downlights.
2. Tin the three pads (5V, DIN or DOUT, GND) at both ends of every strip.
3. Cut wire sets of three (red 5 V, black GND, a third colour for data) and tin both ends:

| Wire sets | Length | Used for |
|---|---|---|
| 20 | 23 cm | the input of strip 1 and the short links between strips |
| 2 | 37 cm | strip 7 to strip 8 and strip 14 to strip 15 (across a cell without LEDs) |
| 1 | 50 cm | strip 21 to strip 22 |
| 11 | 29 cm | downlight input and links (section 9) |
| 1 | 48 cm | downlight 6 to downlight 7 |

The article lists both 22 and 23 cm for the short sets; 23 cm leaves a little slack.

### 8. Install the clock-face strips

Data must flow in the direction of the small arrows printed on each strip. The chain starts at the electronics hub:

1. Strip 1 sits on the mount above the hub support (upper right vertical of column 6). Solder a 23 cm set to each end,
   peel the backing, add a little hot glue to the mount and press the strip on with the arrows pointing up.
2. Route the outgoing set through the wire guide in the support and into the next support. Along the outer edge of the
   clock always use the inner holes of the wire guides, so the sleeves hide the wires.
3. Strip 2 is the top of column 6, then 3 upper left, 4 middle, 5 lower right, 6 bottom, 7 lower left. Solder each
   strip's input to the wires coming from the previous strip and a fresh set to its output.
4. From strip 7 a 37 cm set crosses to strip 8 (upper right of column 4). Strips 8-14 follow the same order in column
   4, then a 37 cm set to strip 15 and strips 15-21 in column 2.
5. From strip 21 (lower left of column 2) the 50 cm set runs to strip 22 (upper left vertical of column 1); strip 23
   is the lower left vertical. Strip 23 needs no output wires.

At every joint, 5V goes to 5V, GND to GND and DOUT of one strip to DIN of the next. A swapped 5V and GND destroys the
strip it reaches.

### 9. Downlights

1. Cut 12 single LEDs from the rest of the roll and tin their pads.
2. Downlight 1 goes in the notch of the top right horizontal support (top of column 6). Solder a 29 cm set to both
   sides and glue it into the notch with the data arrow pointing away from the hub (to the left). Its input set goes
   to the hub (it is connected in section 10).
3. Add downlights 2-6 along the top row, right to left, with 29 cm sets between them. Route the wires through the
   guides at the base of the supports.
4. From downlight 6 run the 48 cm set down the left side to downlight 7 in the middle row (top of column 1), then
   downlights 7-12 left to right with 29 cm sets.

### 10. Wiring and power

#### Pin map

| Nano pin | Goes to |
|---|---|
| D6 | 470 ohm resistor, then DIN of clock strip 1 |
| D5 | 470 ohm resistor, then DIN of downlight 1 |
| A4 | DS3231 SDA |
| A5 | DS3231 SCL |
| A0 | light sensor module AO |
| 5V | + terminal strip (loosen when USB is plugged in) |
| GND | - terminal strip |

#### The DS3231 module

The ZS-042 module charges its battery through a 200 ohm resistor next to the battery holder. The BOM cell is a
non-rechargeable CR2032, which must not be charged: clip that resistor off (it is marked 201 and sits in line with a
small diode), then fit the CR2032. Solder an 8 cm wire to SCL and to SDA and a 12 cm wire to VCC and to GND. SCL goes to
A5, SDA to A4.

#### Light sensor and Nano power wires

Solder a 10 cm wire to the AO pin of the light sensor module and 14 cm wires to VCC and GND. AO goes to A0. The DO pin
and the module's small potentiometer are not used. Solder a 12 cm red wire to the Nano's 5V pin and a 12 cm black wire
to a GND pin.

#### Terminal strips

Bridge all five positions of one strip with its jumper bar: this is the + (5 V) strip. Do the same with the second
strip for GND. Label them. Then connect:

| + strip (red) | - strip (black) |
|---|---|
| power lead + (18 AWG) | power lead - (18 AWG) |
| capacitor + (long leg) | capacitor - (striped side) |
| clock strip 1 5V | clock strip 1 GND |
| downlight 1 5V | downlight 1 GND |
| DS3231 VCC | DS3231 GND |
| light sensor VCC | light sensor GND |
| Nano 5V | Nano GND |

Data wires: solder a 470 ohm resistor between D6 and the data wire of clock strip 1, and another between D5 and the
data wire of downlight 1. Cover each resistor with heat-shrink.

#### Power lead

1. Cut about 60 cm each of red and black 18 AWG wire. Push both through the 8 mm hole from the back of the board into
   the hub and connect them to the + and - strips.
2. On the back of the board, run the pair to the bottom edge and connect them to the barrel-jack screw-terminal
   adapter: red to +, black to -. Hot-glue the adapter to the back of the board so the jack faces down.
3. Before anything else is connected to the strips, plug in the 5 V adapter and measure across the strips with the
   multimeter: about +5 V with the red probe on the + strip. If the reading is -5 V, swap the two wires at the jack
   adapter. Unplug the adapter again.

Do not plug USB into the Nano while its 5 V wire is on the + strip and the adapter is plugged in (the original article
warns about this too). To use USB later, loosen the Nano 5V wire, tape its end, plug in USB, and refit it afterwards.

### 11. First power-up and setting the time

1. Check every joint once more for 5V/GND swaps, then plug in the adapter. The LEDs stay dark for a moment while the
   Nano starts, then the time appears (or a blinking middle bar on each digit if the clock module has no time yet).
2. Loosen the Nano 5V wire, connect USB and open the Serial Monitor at 9600 baud, line ending Newline. Type
   `T 2026-12-20 14:30:00` with your current date and time (24-hour) and press Enter. The clock answers `OK` and shows
   the time in 12-hour form. Type `?` for the other commands; `TEST` lights each segment in chain order, which finds a
   bad joint quickly.
3. Unplug USB and refit the Nano 5V wire.

The DS3231 does not change for daylight saving time: send the `T` command again after the change.

### 12. Fit the sleeves

Slide each sleeve straight onto its support, over the LEDs, with the wires passing through the cut-outs:

| Sleeve | Qty | Positions |
|---|---|---|
| Sleeve1 | 9 | the 6 bottom horizontals, both left verticals and the lower right vertical |
| Sleeve2 | 6 | the top row, downlight hole facing down |
| Sleeve3 | 10 | the 10 inner verticals |
| Sleeve4 | 6 | the middle row, downlight hole facing down |
| Sleeve5 | 1 | the electronics hub (upper right vertical) |

Before Sleeve5 goes on: glue the light sensor so its round sensor sits in the U-shaped cut-out of the hub support,
flush with the front. Arrange the Nano, DS3231 and terminal strips on the hub's back plate with hot glue, without
pulling on any wire.

### 13. Hang it

1. Screw the board half of three Z-clip pairs to the back of the backboard along the top, and the wall halves to the
   wall with fixings that suit your wall (the finished clock weighs several kilograms; use anchors in drywall).
2. Stick two or four bumper pads near the bottom edge on the back so the board stands off the wall evenly.
3. Hang the board, plug in the adapter and hide its lead in the paintable cord cover.

### Troubleshooting

- **Nothing lights:** measure 5 V across the strips; check the Nano 5V/GND wires and the D6 resistor joint.
- **The face lights up to a certain strip and stops, or the rest shows wrong colours:** the DOUT-to-DIN joint after
  the last good strip is broken or that strip is reversed (arrows). Use `TEST` to find it.
- **Blinking middle bars:** the clock module has no time or is not found. Check SDA on A4 and SCL on A5, the module
  power, then send `T` with the time.
- **Digits look wrong but every segment works in `TEST`:** two strips are swapped in the chain; compare with the order
  in section 8.
- **Digits too bright or too dim:** the brightness follows the light sensor. Check that AO (not DO) goes to A0; `S`
  prints the light reading.
- **Upload fails:** select the Old Bootloader processor, install the CH340 driver, and use a USB cable that carries
  data.
- **The adapter gets hot or the clock flickers when many segments are lit:** use the 5 V 4 A adapter from the BOM;
  the firmware limits the LED current to about 3 A.

## Bill of Material and build guide (PDF)

- **Bill of Material (web page):** [open in the browser](https://toolknox.github.io/hawkridge-hidden-shelf-edge-clock/bill-of-material.html) - click straight through to each part.
- More Hawkridge builds: [browse every project with its parts list](https://toolknox.github.io/?utm_source=github&utm_medium=readme&utm_campaign=hidden-shelf-edge-clock)
- [Bill of Material (PDF)](docs/Hidden%20Shelf%20Edge%20LED%20Clock%20with%20Arduino%20Nano%20-%20Bill%20of%20Material.pdf) - every part to buy, with shop links.
- [Build Guide (PDF)](docs/Hidden%20Shelf%20Edge%20LED%20Clock%20with%20Arduino%20Nano%20-%20Build%20Guide.pdf)

## Repository contents

- `firmware/` - Hawkridge's own Arduino Nano firmware (MIT, `firmware/LICENSE`): the sketch `hidden_shelf_clock/` (`hidden_shelf_clock.ino`, `clock_logic.h`, `config.h`), host unit tests in `host-tests/` and a README with the pin map and serial commands.
- `print-files/` - the 9 print files (STL) this build uses: Core2, Core4-Arduino, LEDMount, Sleeve1 to Sleeve5 and the Template2 drilling template, unchanged from the original.
- `source/upstream/` - the files attached to the original Instructable (`Instructable, published 2020-03-15`): the 9 STL files in `files/` and the author's step photos and wiring diagrams in `images/`. The author's Arduino sketch is not included because it has no licence.
- `docs/` - this build guide as Markdown and PDF, the Bill of Material PDF, the upstream file manifest with hashes, the Instructable record and its licence record.
- `.github/workflows/firmware.yml` - the firmware check (host tests + Nano compile).
- `images/` - cover image.

## Credits and license

Original design, files and photos: DIY Machines (Lewis), How to Build a Giant Hidden Shelf Edge Clock - https://www.instructables.com/How-to-Build-a-Giant-Hidden-Shelf-Edge-Clock/ (Instructable `Instructable, published 2020-03-15`).

Creative Commons Attribution-NonCommercial-ShareAlike 4.0 International (CC BY-NC-SA 4.0) - see `LICENSE.md`. The original Instructable, its print files and photos were published by DIY Machines (Lewis) under CC BY-NC-SA 4.0 (Instructables licence record in `docs/upstream-license.txt`). This remix is shared under the same licence: credit the original author, non-commercial use only, and share changes under the same terms. The firmware in `firmware/` was written new by Hawkridge and is MIT licensed (`firmware/LICENSE`); the original Arduino sketch has no licence and is not included.

Changes in this repository: new firmware written by Hawkridge (clamped auto-dimming, a current cap for the 5 V 4 A adapter, a no-time indicator and setting the clock from the serial monitor; compile- and unit-tested, not yet run on a physical build), a Bill of Material with US-available parts (a 5 V 4 A plug-in adapter with a barrel-jack screw-terminal adapter, a 1000 uF rail capacitor, #6 wood screws sized to the countersunk holes, Z-clip hangers), a backboard cut list and setting-out table, and a rewritten build guide. Print files unchanged.
