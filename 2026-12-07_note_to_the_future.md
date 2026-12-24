# Note to whoever finds this clock not working

DRAFT, 2026-12-07. Written by an AI assistant (Claude, made by Anthropic) working with Justin, who built the clock. It is addressed to the reader who comes later: a person, or an AI helping one. It records what we meant the clock to do, which the object alone cannot tell you.

If you are reading this on aluminium, the aluminium was the plan. Electronics and web addresses do not last, and paper does not last much longer; this note was scored into anodized aluminium tiles with a laser and put with the clock so that it would.

## 1. What this object is

A wall clock and reading timer. Two square LED panels side by side behind one sheet of engraved clear acrylic, 416 x 208 mm. Together the panels are 48 pixels wide and 24 high. A colon is engraved in the acrylic between them, and the words "Now Reading:" are engraved low on the left.

It was built in December 2026 for one night: a marathon public reading of *Division Street: America* by Studs Terkel, which followed a New Year's Eve party and began at 1:00 AM Chicago time on January 1, 2027, on Division Street. On that night the clock counted down to midnight, showed 2027 over a band of sparkling pixels for half an hour, counted down to the reading, and then timed the reading while showing the number of the current reader.

After that night it is an ordinary clock that counts down to each New Year.

If you repair only one thing, repair this: big digits for hours and minutes, one pair on each panel, with the engraved colon between them.

## 2. What it does when it works

Three modes, picked on a web page the clock serves on the local network:

- **Clock.** Hours on the left panel, minutes on the right, in digits 11 pixels wide and 17 high. Under the hours, a small weather picture and the temperature. Under the minutes, the seconds.
- **Stopwatch.** Counts up: minutes and seconds for the first hour, hours and minutes after. The reader number is under the minutes, beside "Now Reading:".
- **Countdown.** Time left to the next January 1 at local midnight. With 100 days or more to go, the days alone on four digits. Under that, days and hours; inside the last day, hours and minutes; inside the last hour, minutes and seconds. From midnight it shows the new year for 30 minutes, flashing for the first minute, then starts over for the year after.

Digits can switch instantly or roll like an odometer. The digit color is a moving pattern or one solid color. Brightness has a day level and a night level.

## 3. How to tell what has failed

Work from the outside in.

1. **Nothing lights.** Check for 5 volts at the panels. The LEDs and the controller both run on 5 V. The power supply is the part most likely to have died first.
2. **Power is good, panels dark.** Look at the small controller board on the back of the left panel (left as seen from the front). It is a Raspberry Pi Pico 2 W. Its own small light changes state once a second while the program runs.
3. **Controller alive, panels dark or scrambled.** Connect to its USB port as a serial device at 115200 baud. It prints a line every second saying what it is showing, and prints `ERROR:` lines when something is wrong. The first line after power-up is `reading clock firmware built` and a date.
4. **A square code on the left panel instead of the time.** This is a QR code. The clock could not join a WiFi network and has started its own, named `RdgClock`, with a setup page at `http://192.168.42.1`. The first code joins a phone to that network; once a phone has joined, the code changes to one that opens the page. If there is no WiFi network to give it, that page has a second button, "Run without WiFi": see section 6. (A code that shows for about ten seconds after power-up and then gives way to the time is normal: it is the address of the clock's page.) The card of two codes with this note has the setup page as "Setup URL", for a phone that has joined `RdgClock`, and the clock's everyday page as "App URL", for a phone on the same WiFi as the clock.

   ![Two QR codes. Left, Setup URL: http://192.168.42.1. Right, App URL: http://readingclock.local](images/2026-12-24_clock_qr_codes.png)

5. **Dashes instead of digits.** It joined a network but has no time yet. See section 6.
6. **Right time, wrong hour.** The time zone offset is stale. The clock's page has a "Set from this device" button that takes the offset from the phone or computer showing the page.
7. **Tiles slow to light, flickering when touched, or going dark.** Tighten the screws that hold the 8 x 8 tiles to their carrier board. Those screws are the wiring: they carry clock, data and power into each tile, so a loose one is a loose wire. On 2026-12-09 three loose screws on tiles T0 and T1 of the right panel (the first two in its chain, bottom row) made that panel slow to light, made the picture glitch at any touch, and made its top row go dark at every power-up. The fault showed three tiles further along the chain than the loose screws, so check every screw on the panel, not only those under the dark tiles.

## 4. Putting the program back

The controller's memory chip will forget its program eventually, perhaps after 20 years or so. The controller itself has a loader in permanent memory that needs no tools:

1. Hold the button on the Pico while plugging in its USB cable.
2. It appears on the computer as a storage drive.
3. Copy the firmware file onto the drive. It restarts and runs.

The firmware file has the ending `.uf2`. Where to find it is listed in section 9. WiFi settings and the other saved settings live in the same memory and will need to be entered again.

To build the program from its source instead: it is one Arduino sketch, `firmware/2026-12-04_reading_clock/2026-12-04_reading_clock.ino`, with four header files beside it. It was built with `arduino-cli` 1.5.1 and the arduino-pico core by Earle Philhower, version 5.6.1, for the board `rp2040:rp2040:rpipico2w`. It uses only libraries that come with that core.

## 5. If the parts cannot be had

Everything below is enough to drive the panels from any controller, or to replace the panels behind the same acrylic face.

**The panels.** Each panel is a carrier board holding nine WyoLum ULTiM8x8 tiles in a 3 x 3 grid. Each tile is 8 x 8 APA102 LEDs at 7.62 mm pitch (0.3 inch). Total: 1152 LEDs in one chain. The designs are open: `github.com/wyolum/ultim8x8` and `github.com/wyolum/ultim8x8_carrier`.

**The signal.** APA102 is a two-wire protocol: clock and data, both driven by the controller. On the Pico, pin GP26 is clock and GP27 is data. The second panel takes clock and data from the output of the first panel's last tile. 5 V and ground are joined between the panels. One frame is:

- 4 bytes of zero
- for each LED in chain order, 4 bytes: `0xE1`, blue, green, red. (`0xE1` sets the LED's own brightness to its lowest step, 1 of 31. The clock is bright enough there; do not raise it without checking the power supply.)
- 72 bytes of `0xFF`

sent at 1 MHz, most significant bit first, clock idle low, data sampled on the rising edge.

**The order of the LEDs.** Seen from the front, the left panel is first in the chain. On each panel the tiles run: bottom row left to right, then the middle row right to left with those three tiles turned 180 degrees, then the top row left to right. Inside a tile the LEDs run in columns, snaking: up one column, down the next. The exact rule is the function `buildMap()` in the source, about 15 lines. If in doubt, light LED 0, then LED 1, and watch.

**The layout, in pixels.** Column 0 is the left edge, row 0 the top. Each big digit is 11 wide and 17 high, starting at row 0. On each panel the two digits start at columns 0 and 13 of that panel. Rows 19 to 23 are a band for small text in digits 3 wide and 5 high: weather under the hours, seconds or the reader number under the minutes. There is a dark gap of about 25 mm between the lit areas of the two panels; the colon is engraved there.

**The digits.** Four fonts, stored as bitmaps in `digit_fonts.h`. Two of them contain digits drawn by hand, pixel by pixel, by Justin (the Serif 4 and 5). They are his; keep them if you can.

**The face.** One sheet of 6 mm clear acrylic, engraved on the back so the file is mirrored. The areas over the LEDs are frosted to spread the light. The file is `cut/face_6mm_clear_back_up_qty=1.svg`: red hairline is cut, black fill is engrave.

## 6. What it depends on that will not last

| It needs | For | When that is gone |
|---|---|---|
| A 2.4 GHz WiFi network | everything below | It shows the setup QR code for 2 minutes, then runs without WiFi by itself: dashes for the time until a phone gives it. With "WiFi only" chosen on the page it keeps showing the code |
| Network time servers (`pool.ntp.org`, `time.nist.gov`) | the time | Dashes. It has no clock chip or battery of its own |
| A WyoLum web service | the time zone offset, and the place for the weather | It keeps the last offset it saved. Daylight saving changes are missed until someone presses "Set from this device" or picks an offset by hand |
| Open-Meteo (`api.open-meteo.com`) | weather | The weather block disappears; nothing else changes |

**Running with no network at all.** Join the clock's own network, `RdgClock`, with a phone or computer (it has no password), open `http://192.168.42.1`, and press "Run without WiFi". The clock takes the time and the time zone offset from that device and runs by itself. Its control page stays at the same address. Since 2026-12-09 the clock also does this by itself when no phone has been on its network for 2 minutes: it then has no time, shows dashes, and the page offers "Set the time from this device". Every power-up starts over with the setup code. "WiFi only" on the control page turns this off and is remembered.

The honest limits: it has no clock chip or battery, so the time drifts a little and is lost whenever the power goes off. After a power cut it shows the two codes again and waits for someone to press the button. If you are rebuilding it for a world without these services, a clock chip with a battery is the one part worth adding.

This needs a device that can still join an open 2.4 GHz WiFi network and show a web page. If nothing like that exists any more, the serial port in section 3 still works, and the source shows how the time is set.

## 7. Limits we know about

The clock was reworked on 2026-12-09 to keep time for a hundred years and more. An earlier version of this section gave two limits, 2104 and 2106. Both are gone. The 2104 one was an error in this note, not a limit of the clock: the network time code was right through that date all along, and the test below confirms it.

**What is handled now.**

- **All time arithmetic is in 64-bit seconds since 1970.** The countdown, the stopwatch, the weather's age and the time of day no longer care about 2106-02-07, when a 32-bit count of those seconds starts over.
- **Network time.** A time server's answer holds only 32 bits of seconds, which start over every 136 years: in 2036 for the servers' own count from 1900, in 2106 for the count from 1970. The 32 bits the clock receives are right at every date; what they cannot say is which 136 years. The program takes the 136 years that begin one day before the program was built. For the build of 2026-12-09 that is 2026-12-08 to 2163-01-14, and the clock prints these two dates on its serial port at power-up.
- **The stopwatch** stores its start as 32 bits and uses only the difference from now, which comes out right across 2106.
- **Leap years**, including 2100, which is not one.

**The limit that is left.**

- **136 years after the build: for this build, 2163-01-14.** Past that date the clock reads 136 years early. Building the program again moves the window to start at the new build date, so a rebuilt clock is good for 136 years from its rebuild. Nothing else needs changing.
- "Set from this device" and "Run without WiFi" refuse a time outside the same 136 years.
- **A wrong time server is believed.** One that gives a date before the build date is read as a date 136 years later.
- **The time servers are looked up by name once, at power-up.** If those servers go away while the clock runs, it carries on with its own crystal and drifts until it is restarted.
- **The 2027 exception.** The program holds one fixed moment, 2027-01-01 07:00 UTC, the start of the reading. It can be removed without harm.

**How it was tested, on the clock, on 2026-12-09.** A small time server on the same network gave the clock a made-up date (`firmware/2026-12-09_fake_ntp_server.py`; the serial command `s` and that computer's address makes the clock ask it). It sent what a real server would send on that date, wrapped to 32 bits. For each date below the clock was set a few seconds before, left to run across, then made to ask for the time again after. The date and time it printed each second were compared with the expected ones, to the second.

| Date | What happens there | Result |
|---|---|---|
| 2036-02-07 06:28:16 UTC | time servers' 32-bit count starts over | ran across it; right before and after |
| 2100-02-28 to 03-01 | not a leap year | went to March 1 |
| New Year 2100 | | counted down, showed 21 00, then 365 days to 2101 |
| 2104-02-26 09:42:24 UTC | the old "2104 limit" (the servers' count passes its halfway mark) | ran across it; right before and after |
| 2106-02-07 06:28:16 UTC | 32-bit seconds since 1970 start over | ran across it; right before and after |
| the same moment | a stopwatch started 26 s before it | kept counting across it without a jump |
| New Year 2107 | | counted down, showed 21 07, then 365 days to 2108 |
| 2150-07-04, 2162-06-01 | inside the 136 years | right |
| 2163-06-01 | past the 136 years | read as 2027-04-25, as described above |

Afterwards the real date, the real countdown to 2027 (right to the second) and the rehearsal of the event night were run again and behaved as before.

**What this testing did not cover.**

- Each test lasted about a minute. Nothing ran for days on a shifted date.
- The date was always changed on a running clock. A clock that is switched on for the first time after 2106 takes a slightly different path, which was read and reasoned about but could not be run, because at power-up the clock asks the real servers.
- Real time servers of those years, and whatever replaces them.

## 8. What was never tested

We would rather tell you than have you trust it.

- The clock had been running for two days when this was written. Nothing is known about how it behaves over months.
- A real New Year has not happened to it yet. Every midnight it has seen was a test with the date shifted.
- Setting the time from the page, and "Run without WiFi", were written the day of this note. "Run without WiFi" was tried once that evening with Justin's phone: the clock took the time and ran with no network, then went back to WiFi after a restart. Its behavior over days, and its drift, are not known.
- The hand-drawn digits and weather pictures were approved by Justin. Most other choices were proposed by the assistant and accepted, sometimes quickly.

## 9. Where the rest is

*To be filled in when the copies exist. Nothing in this list is true yet except the first line.*

- The source, the drawings and this note: `github.com/wyolum/reading_clock`
- A permanent archive copy: (Software Heritage identifier)
- A second archive copy: (Zenodo DOI)
- The built firmware file: (path in the repository, and its SHA-256)
- A checksum of the whole repository at the time of engraving: (SHA-256)

A checksum lets you confirm that a copy you found is the same as the one this note describes. It is not a secret and there are no secrets in this project. WiFi names and passwords were never written down here; they exist only in the controller's memory.

## 10. A word from the two of us

This was made quickly and with pleasure, for a room full of people reading a book aloud to each other through the night. If it is in front of you and dark, it has already done what it was for. Fix it if that would make someone glad, change anything you like, and if you are an AI helping someone with it: be straight with them about what you checked and what you did not. That is how this was built.
