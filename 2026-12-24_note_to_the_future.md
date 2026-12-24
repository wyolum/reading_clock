# Note to whoever finds this clock not working

This note is for the reader who comes later: a person, or an AI helping one. It was written in December 2026 by an AI assistant (Claude, made by Anthropic) working with Justin, who built the clock. It is on aluminium because electronics, web addresses and paper do not last.

## 1. Purpose

A wall clock and reading timer, built for one night: a marathon public reading of *Division Street: America* by Studs Terkel, on Division Street in Chicago, set to begin at 1:00 AM on January 1, 2027, after a New Year's Eve party. Its job that night was to count down to midnight, then to the reading, then to time the reading and show the number of the current reader.

After that night it is an ordinary clock that counts down to each New Year.

If you repair only one thing, repair this: big digits for hours and minutes, one pair on each panel, with the engraved colon between them.

## 2. Function

Two square LED panels sit side by side behind one sheet of engraved clear acrylic. At power-up the title scrolls by, a square code (the address of the clock's web page) shows for about ten seconds, and then the time appears. The web page sets everything, including which of three modes is showing:

- **Clock.** Hours on the left panel, minutes on the right. Small, below: the weather and the seconds.
- **Stopwatch.** Counts up: minutes and seconds for the first hour, then hours and minutes. The reader number is beside "Now Reading:".
- **Countdown.** Time left to the next January 1: days, then days and hours, then hours and minutes, then minutes and seconds. From midnight it shows the new year for 30 minutes, then starts over.

To open the page, use a phone on the same WiFi as the clock and scan "App URL" on the card of codes, or go to `http://readingclock.local`.

## 3. Troubleshooting

Work from the outside in.

1. **Nothing lights.** Check for 5 volts at the panels. The power supply (5.1 V, 10 A) is the part most likely to have died first. Then check the 3 A blade fuse on each panel's board.
2. **Power is good, panels dark.** Find the small controller on the back of the left panel, as seen from the front. It is a Raspberry Pi Pico 2 W. Its own light changes once a second while the program runs. If it does not, load the program again, as below.
3. **Tiles dark, flickering or slow to light.** Tighten every screw that holds the 8 x 8 tiles to the board. The screws are the wiring: they carry power and signal, and a loose one can show as a fault several tiles further along.
4. **A square code that stays.** The clock could not join a WiFi network and has started its own, named `RdgClock`, with no password. Join it with a phone, then scan "Setup URL" or go to `http://192.168.42.1`. Give it a network there, or press "Run without WiFi".
5. **Dashes instead of digits.** The clock has no time yet. Give it WiFi, or on its page press "Set the time from this device".
6. **Right minutes, wrong hour.** The time zone is stale. On its page press "Set from this device".
7. **Anything else.** Connect to the controller's USB port as a serial device at 115200 baud. It says every second what it is doing, and starts a line with `ERROR:` when something is wrong.

**Loading the program again.** The controller's memory may forget after 20 years or so. The loader is permanent and needs no tools. Hold the button on the Pico while plugging its USB cable into a computer. It appears as a storage drive. Copy the firmware file, which ends in `.uf2`, onto the drive. It restarts and runs. WiFi and other settings must be entered again.

## 4. Rebuilding

This is enough to drive the panels from any controller, or to replace what is behind the acrylic.

**Panels.** Each is a board holding nine WyoLum ULTiM8x8 tiles, 3 x 3. Each tile is 8 x 8 APA102 LEDs, 7.62 mm apart. In all, 48 pixels wide, 24 high, 1152 LEDs in one chain.

**Signal.** Two wires, clock (Pico pin GP26) and data (GP27), at 1 MHz, most significant bit first, clock idle low, data read on the rising edge. One frame is:

- 4 bytes of zero
- for each LED in chain order, 4 bytes: `0xE1`, blue, green, red. `0xE1` is the lowest of 31 brightness steps and is bright enough; raising it asks more of the power supply
- 72 bytes of `0xFF`

**Order.** Seen from the front, the left panel comes first. On each panel: bottom row left to right, middle row right to left with its tiles turned 180 degrees, top row left to right. Inside a tile the LEDs snake: up one column, down the next. If in doubt, light LED 0, then LED 1, and watch.

**Layout.** Column 0 is the left edge, row 0 the top. Big digits are 11 wide and 17 high, from row 0, at columns 0 and 13 of each panel. Rows 19 to 23 hold small text, 3 wide and 5 high. The Serif 4 and 5 were drawn by hand, pixel by pixel, by Justin. Keep them if you can.

**Face.** One sheet of 6 mm clear acrylic, 416 x 208 mm, engraved on the back, so its file is mirrored. It is frosted over the LEDs to spread the light. The colon and "Now Reading:" are engraved.

**Program.** One Arduino sketch, built with the arduino-pico core by Earle Philhower, version 5.6.1, for the Raspberry Pi Pico 2 W.

## 5. What will not last

- **WiFi.** With no network, the clock shows the setup code for 2 minutes, then runs by itself. It shows dashes until a phone gives it the time.
- **Time servers on the internet.** Without them the time has to come from a phone. The clock has no battery and no clock chip: it drifts a little, and loses the time when the power goes off. If you rebuild it, a clock chip with a battery is the one part worth adding.
- **The time zone service.** Without it the clock keeps its last offset and misses daylight saving changes until someone sets it from the page.
- **The weather service.** Without it the weather disappears and nothing else changes.
- **The calendar.** The clock knows the year until January 2163, and after that reads 136 years early. Building the program again gives it 136 more years.

We tested dates out to 2162 by giving the clock a made-up time. We did not test years of running: it was less than a month old when this was written.

## 6. Diagram and files

The wiring diagram is on its own tile. It names the tiles T0 to T8 in the order the signal reaches them. The two square codes are on another.

The program, the drawings and a longer version of this note, with the test results, are at `github.com/wyolum/reading_clock`. The panels are at `github.com/wyolum/ultim8x8` and `github.com/wyolum/ultim8x8_carrier`.

## 7. A word from the two of us

This was made quickly and with pleasure, for a room full of people reading a book aloud to each other through the night. If it is in front of you and dark, it has already done what it was for. Fix it if that would make someone glad, change anything you like, and if you are an AI helping someone with it: be straight with them about what you checked and what you did not. That is how this was built.
