# Reading clock

A large clock and reading timer: two 3 x 3 panels of [ULTiM8x8](https://github.com/wyolum/ultim8x8) LED tiles side by side, 48 x 24 pixels, behind a laser-engraved acrylic face. Each panel is one [ULTiM8x8 carrier board](https://github.com/wyolum/ultim8x8_carrier); a Raspberry Pi Pico 2 W on the first one drives both.

It was built for a marathon reading of *Division Street: America* by Studs Terkel that starts at 1:00 AM Chicago time on Jan 1, 2027: it counts down to the New Year and then to that moment, then times the reading and shows the number of the current reader.

**Status, 2026-12-05:** one clock is built and running. The firmware and the face were written and drawn by an AI assistant (Claude) working with Justin; "I" in the source comments is the assistant.

![The clock showing 10:40 PM, with the weather under the hours](images/2026-12-05_clock_photo.jpg)

*The first build, 2026-12-05, in Clock mode: 12 hour time in the Serif font with the Spiral colors, the weather block under the hours, seconds and PM under the minutes.*

## What it does

- **Clock:** time of day from NTP, 24 hour or 12 hour with AM/PM, seconds in small digits, and a small weather block (icon and temperature from [Open-Meteo](https://open-meteo.com)).
- **Stopwatch:** counts up, survives a power cut. This is the reading timer, with the reader number beside the engraved "Now Reading:".
- **Countdown:** the New Year countdown, every year: the time left until the next Jan 1 at midnight in the clock's own time zone. With 100 days or more to go it shows the days alone on all four digits (0364); under that, days and hours, then hours and minutes, then minutes and seconds. The one exception is 2027, which is always midnight Chicago time, for the reading. From midnight to 12:30 AM it shows the new year (flashing for the first minute) over a sparkling bottom band, then starts over for the year after. In 2027 only, after the celebration it counts down to the reading at 01:00 Chicago time (07:00 UTC) and turns into the stopwatch.
- **Web page** served by the clock: a live, pixel for pixel picture of the display (below), mode, reader number, digit font, digit colors, digit change, brightness with night dimming, time zone, weather. On the same network the page is at `http://readingclock.local`; a device that cannot look up `.local` names (Android before version 12) needs the clock's numeric address, which it prints on its USB serial port when it joins.
- **Digit change:** Instant, where a digit just switches, or Odometer, where each changing digit rolls into the next one: up when counting up, down in the countdown, and through every number in between, the shorter way around, when it jumps (Reset, a mode change).
- **WiFi setup:** with no saved network, or one it cannot join, the left panel shows one QR code at a time: first one to join the clock's own access point, then, once a phone has joined, one to open its setup page. That page can also start the clock with no network at all ("Run without WiFi"): it takes the time from the phone or computer and keeps its control page on its own access point. There is no clock chip, so that time is lost in a power cut. If no phone joins the access point for 2 minutes the clock starts running without WiFi by itself: the access point and the page stay up, the stopwatch works, and the time shows dashes until a phone gives it ("Set the time from this device"). "WiFi only" on the control page turns that off, and the choice is kept.

![The top of the clock's web page: the 48 x 24 display drawn dot for dot, showing 7:22 AM with the weather](images/2026-12-07_web_page_pixel_display.png)

*The top of the clock's web page, 2026-12-07: the page draws every LED as a dot, in the clock's own colors, and follows the display several times a second. Here Clock mode at 7:22 AM, the seconds caught mid-roll. Off LEDs are drawn white, like the clock's face.*

## Files

| Folder | What is in it |
|---|---|
| `firmware/2026-12-04_reading_clock/` | The Arduino sketch (arduino-pico core, board `rp2040:rp2040:rpipico2w`) and its generated headers |
| `firmware/*.py` | The scripts that write those headers: digit fonts, the time zone map, the setup QR codes |
| `firmware/2026-12-05_rgb_test/`, `firmware/2026-12-05_rainbow_test/` | Test patterns for a newly built panel |
| `cut/` | Laser files for the 6 mm clear acrylic face (engraved on the back, so mirrored) and its settings coupons |
| `scad/` | The face builder and the OpenSCAD model of the stack |
| `stl/` | Printed cell dividers, and the wall hanger from the WyoBean clock in the ultim8x8 repo |
| `images/` | Mockups, previews and the scripts that draw them |

## Build

```
arduino-cli compile -b rp2040:rp2040:rpipico2w firmware/2026-12-04_reading_clock
arduino-cli upload -p <port> -b rp2040:rp2040:rpipico2w firmware/2026-12-04_reading_clock
```

Wiring: GP26 is the APA102 clock and GP27 the data, as on the carrier board. The second panel's first tile takes its clock and data from the first panel's last tile; 5 V and GND are tied across the gap.

## Things to know

- The two OpenSCAD files in `scad/` and `2026-12-04_build_clock_viewer.py` use light box model files that are not in this repo, so they do not build from a fresh clone. The STL in `stl/` and the pictures in `images/` are their output.
- The Serif and Round digit fonts are 11 x 17 pixel drawings made from the Times New Roman Bold and Arial Rounded Bold fonts installed with macOS; `firmware/2026-12-05_build_digit_fonts.py` needs those font files to run.
- The time zone map is Natural Earth 110m land data (public domain).
- In Auto, the UTC offset and the place for the weather come from a WyoLum web service that looks them up from the network's public address. The place is then sent to Open-Meteo, rounded to two decimals, every 20 minutes while the weather block is on. Without that service the clock keeps its last offset; "Set from this device" on the page takes the offset from the phone or computer showing the page instead, and sets the time too if the clock has no network time.
- Nothing here has been run for long: the first full build was on 2026-12-05.

## License

MIT, see [LICENSE](LICENSE).
