// 2026-12-04 Reading clock: network, time, and a two-panel display.
// Pico 2 W. Test over USB serial at 115200.
//
// Display: two 3x3 ULTiM8x8 carriers side by side, 48 x 24 pixels, one chain
// of 1152 APA102. GP26 (pin 31) -> clock, GP27 (pin 32) -> data, hardware SPI1,
// as on the carrier. The second carrier has no Pico: its first tile's inputs
// (its Pico socket pins 31 and 32) are jumpered to the first carrier's T8
// clock out and data out, plus ground. NOT TESTED on two panels.
//   - Access point up: the address to open, 192.168.42.1, two numbers per panel.
//   - Joined: HH and MM (24 hour) in 11 x 17 digits, hours on the left panel
//     and minutes on the right (the etched colon sits in the gap), the reader
//     number in 3 x 5 digits flush left under the minutes.
//   - Dashes while there is no time yet.
//
// Power-up:
//   1. Saved WiFi name and password are read from flash (EEPROM emulation).
//   2. If there are any, try to join for JOIN_MS. The title scrolls by meanwhile;
//      if it is over first, "joining wifi ..." shows until the clock has joined.
//   3. If there are none, or the join fails, start an open access point named
//      AP_NAME. The left panel shows one QR code at a time (Justin 2026-12-09;
//      the right panel is dark): first the code that joins a phone to the access
//      point, then, once a phone has joined, the code that opens
//      http://192.168.42.1 (most phones pop the page up by themselves after
//      joining): type the WiFi name and password, save.
//      The clock stores them and restarts.
//      If no phone is on the access point for AP_ALONE_MS (Justin 2026-12-09:
//      "If nobody connects within 2 minutes... assume run without wifi"), the
//      clock runs without WiFi: the access point and its page stay up, the
//      display shows dashes until a phone gives it the time, and the stopwatch
//      works. Nothing about this is saved, so every power-up starts at 2 again.
//      "WiFi only" on the page (saved) turns this off: the setup codes stay.
//      If saved credentials exist and the clock still has no time and no
//      running stopwatch after AP_RETRY_MS, it restarts to try them again, so a
//      hotspot that was switched on late is still found.
//   4. Once joined: time from NTP, the UTC offset from the WyoLum service
//      (it looks up the zone from the public address of the network).
//      The offset is fetched again every OFFSET_REFRESH_MS.
//   5. A small page at http://readingclock.local (or the address printed on
//      serial) controls the clock:
//        - reader number: + and - buttons and a text box
//        - mode: Clock (time of day), Stopwatch (counted up: minutes and seconds
//          for the first hour, hours and minutes after that), or Countdown
//          (Justin, 2026-12-07): the New Year countdown, every year. It
//          shows the time left until the next Jan 1, 00:00 in the clock's
//          own time zone (2027 alone: 00:00 Chicago time, always), as days and hours while a day or more is left,
//          hours and minutes inside the last day, minutes and seconds
//          inside the last hour. From midnight it shows the new year for
//          half an hour (flashing for the first minute, confetti below),
//          then starts over for the year after that.
//          One year is special: the reading starts 2027-01-01 01:00 Chicago
//          time (07:00 UTC, a fixed moment). After the 2027 celebration the
//          countdown shows the time left to the reading, and at zero it
//          switches itself to Stopwatch, reset and running from that
//          moment: the reading timer. That happens once (saved in flash);
//          picked up to a week late, after a power cut, it still does it.
//        - stopwatch: Start, Pause, Stop and Reset, on the page only in Stopwatch
//          mode, under the time (Justin, 2026-12-05). Start also switches the
//          display to Stopwatch mode, for a Start sent from a page left open
//          in another mode. Pause holds the time and Start carries on from
//          it. Stop holds the time too, but ends the run: the next Start begins
//          at 00:00. Reset clears to 00:00 and leaves it not running, at any
//          time. Stop and Reset ask first when there is a run to lose.
//        - time zone: Auto (the WyoLum offset) or a fixed offset from a list
//        - brightness (Justin, 2026-12-05): a day level and a night level, each
//          1 to 100 %, and the night hours. Defaults 38 % by day (the level the
//          clock always ran at), 10 % from 22:00 to 07:00. Night dimming can be
//          switched off, and it only acts in Clock mode: the countdown and the
//          stopwatch, which run through the night of the reading, stay at the
//          day level. 100 % is still the LED's lowest global setting (1/31).
//        - digit font (Justin, 2026-12-05): Blocky (solid square strokes, the
//          default), Serif (Times New Roman Bold; he found it ragged at this
//          size), Round (Arial Rounded Bold) or Segment (classic LED seven
//          segments: bars with pointed ends that merge where they meet, with
//          a small notch left at each joint; he picked this over a version
//          with full-length bars). For the big time digits only. The bitmaps are in
//          digit_fonts.h, written by 2026-12-05_build_digit_fonts.py.
//      The page keeps its scroll position when a setting is changed.
//      A running stopwatch is kept as a start time in flash, so it carries on
//      across a power cut once the network time is back.
//
// The access point is open, so the WiFi password crosses the air unencrypted
// during setup. Do the setup somewhere you are comfortable with that.
//
// Serial commands, one per line:
//   x    forget the saved WiFi and restart into the access point
//   r N  set the reader number, 0 to 999
//   m N  set the mode: 0 clock, 1 stopwatch, 2 countdown (saved)
//   n N  for testing: pretend the New Year comes N seconds from now, with a
//        20 s celebration; then the real countdown is back by itself
//   y N  for testing: the whole event night: the New Year N seconds from
//        now, the 20 s celebration, the reading 40 s after midnight
//   k N  for testing: pretend the reading starts N seconds from now. The
//        timer a test kickoff starts is not saved. k 0 ends the test: the
//        real date is back, and so are the mode and the stopwatch as they
//        were before the test kickoff. A restart does the same.
//   a    for testing: restart into the access point once, keeping the saved WiFi
//   i N T  for testing: weather icon N (0 to 8) with T degrees; i -1 ends it
//   t N Y  for testing: the countdown reads the time as N s before Jan 1 of year Y; t 0 ends it
//   s A.B.C.D  for testing: take the network time from the time server at that address (one that
//          gives a made-up date) so the whole clock lives on that date; s 0 goes back to the real servers
//   j N  show the "joining wifi ..." start-up text for N seconds
//   q N  show the WiFi setup codes for N seconds without leaving WiFi
//   w    swap which half of the display is first in the chain. With only one
//        panel connected it shows the hours half; after w, the minutes and
//        reader half. Not saved: power-up is always hours first.
//
// Every second it prints the local time, the reader number and the state.
#include <WiFi.h>
#include <WebServer.h>
#include <DNSServer.h>
#include <EEPROM.h>
#include <HTTPClient.h>
#include <WiFiClientSecure.h>
#include <LEAmDNS.h>
#include <time.h>
#include <SPI.h>
#include <hardware/watchdog.h>              // scratch register for the serial "a" command
#include "digit_fonts.h"                    // DIGIT_FONT, from 2026-12-05_build_digit_fonts.py
#include "qr_setup.h"
#include "splash_font.h"
#include "qr_encode.h"                       // AP_NAME, QR_JOIN, QR_PAGE, from 2026-12-05_build_setup_qr.py
#include "world_map.h"                      // WORLD_PATH, from 2026-12-04_build_world_map.py

// ---------- display ----------
// Where the countdown is right now, see cdNow(). Up here because the Arduino build writes the function
// prototypes above the first function, and a type they use must be known by then.
struct Cd {
  int ph;                                   // the part, 0 to 2, see above
  int a, b;                                 // the two numbers shown
  long left;                                // seconds until this part ends; in parts 0 and 2 the time counted down
  int year;                                 // part 1: the year shown
  bool flash;                               // part 1: still in its flashing start
  bool kick;                                // the reading starts now, or should have: left = seconds since
};
const int PW = 24;                          // pixels per panel side
const int DW = 2 * PW, DH = PW;             // whole display
const int NP = PW * PW, NLED = 2 * NP;
const int MAP_VARIANT = 13;                 // tile pixel order, confirmed on the first carrier 2026-11-29
bool leftPanelFirst = true;                 // the panel with the Pico is the left one, seen from the front;
                                            // the w command swaps it, to see the right half on a single panel
const uint32_t SPI_HZ = 1000000;
const int END_BYTES = (NLED + 15) / 16;
const int TIME_H = 17, TIME_W = 11, TIME_T = 3;   // time digits: rows, columns, stroke
const int READER_Y = 19;                    // top row of the reader number
int colR = 255, colG = 150, colB = 50, scale = 96;   // amber; APA102 global brightness is fixed at 1/31. scale is
                                            // set every pass of loop() from the brightness settings

uint8_t fb[DH][DW];                         // 0 off, 1 on

// Font of the big time digits, picked on the web page: 0 is the seven-segment one drawn by bigDigit(),
// 1 and up are the bitmaps in digit_fonts.h.
const int N_FONT = 1 + N_BITMAP_FONT;
const char *FONT_NAME[] = {"Blocky", "Serif", "Round", "Segment"};
static_assert(sizeof(FONT_NAME) / sizeof(FONT_NAME[0]) == N_FONT, "FONT_NAME must name every font in digit_fonts.h, plus Blocky");
int fontActive = 0;                         // set from the saved setting on every pass of loop()

// Pattern behind the digits, picked on the web page. The digits are a mask: only their pixels light, and
// each takes the color the pattern has at that place (Justin, 2026-12-04). "None" is plain amber.
// "Amber" (0) is no longer offered (Justin, 2026-12-05: "get rid of the amber preset"): the page has no button
// for it, /bg refuses it, and a saved 0 loads as Solid. The numbers of the others are unchanged, so saved
// settings keep their meaning. Amber itself is still what the WiFi setup screen is drawn in.
// "Solid" (Justin, 2026-12-05) is one color for every digit pixel, picked on the page and kept in cfg.sol*.
const int N_BG = 7;
const int BG_SOLID = 6;
const char *BG_NAME[N_BG] = {"Amber", "Drift", "Rainbow", "Spiral", "Plasma", "Aurora", "Solid"};
int solR = 255, solG = 255, solB = 255;     // the Solid color; copied from the saved setting by loadConfig and /color
const int BG_LEVEL = 255;                   // pattern brightness in the digits, out of 255
const float GAP_PX = 3.3f;                  // dark band between the two lit fields, in pixels (25.1 mm / 7.62)
const uint32_t BG_FRAME_MS = 80;            // redraw interval while a pattern runs
int bgActive = 0;                           // 0 none; set from the saved setting, 0 during WiFi setup

// h, s, v all 0 to 255; h wraps
void hsvToRgb(int h, int s, int v, int &r, int &g, int &b) {
  h &= 255;
  int region = h * 6 / 256, f = h * 6 % 256;
  int pp = v * (255 - s) / 255, q = v * (255 - s * f / 255) / 255, t = v * (255 - s * (255 - f) / 255) / 255;
  switch (region) {
    case 0: r = v; g = t; b = pp; break;
    case 1: r = q; g = v; b = pp; break;
    case 2: r = pp; g = v; b = t; break;
    case 3: r = pp; g = q; b = v; break;
    case 4: r = t; g = pp; b = v; break;
    default: r = v; g = pp; b = q; break;
  }
}

// The pattern's color at pixel (x, y) at time t seconds. gx is x measured across both panels as one picture,
// with the gap between them counted, so a pattern runs straight through the seam.
// Where each moving term of the patterns is in its cycle, worked out once per frame from the 64 bit
// microsecond counter. Before 2026-12-07 the patterns took millis() as a float: that loses its fine steps
// as the clock stays up (64 ms steps after 12 days, coarser than a frame) and jumps when millis() wraps
// at 49.7 days. H: hue terms, 0 to 256 (hsvToRgb's full turn). A: sine terms, radians, 0 to 2 pi.
float bgH6, bgH15, bgH40, bgH50, bgA11, bgA17, bgA21, bgA30, bgA50, bgA70, bgA100, bgA130;
void bgTick() {
  double t = time_us_64() * 1e-6;             // seconds since power-up; exact to a microsecond for 285 years
  const double TAU = 6.283185307179586;
  bgH6 = (float)fmod(t * 6, 256); bgH15 = (float)fmod(t * 15, 256); bgH40 = (float)fmod(t * 40, 256); bgH50 = (float)fmod(t * 50, 256);
  bgA11 = (float)fmod(t * 0.11, TAU); bgA17 = (float)fmod(t * 0.17, TAU); bgA21 = (float)fmod(t * 0.21, TAU);
  bgA30 = (float)fmod(t * 0.3, TAU); bgA50 = (float)fmod(t * 0.5, TAU); bgA70 = (float)fmod(t * 0.7, TAU);
  bgA100 = (float)fmod(t, TAU); bgA130 = (float)fmod(t * 1.3, TAU);
}
void bgColor(int x, int y, int &r, int &g, int &b) {
  float gx = x + (x >= PW ? GAP_PX : 0), cx = gx - (DW + GAP_PX - 1) / 2, cy = y - (DH - 1) / 2.0f;
  switch (bgActive) {
    case 1:  // drift: a slow, wide color field
      hsvToRgb((int)(bgH6 + 40 * sinf(gx * 0.09f + bgA21) + 40 * sinf(y * 0.13f - bgA17)), 255, BG_LEVEL, r, g, b);
      break;
    case 2:  // rainbow: diagonal bands
      hsvToRgb((int)((gx + y) * 6 - bgH40), 255, BG_LEVEL, r, g, b);
      break;
    case 3:  // spiral, centered on the seam
      hsvToRgb((int)(atan2f(cy, cx) * 40.74f + sqrtf(cx * cx + cy * cy) * 8 - bgH50), 255, BG_LEVEL, r, g, b);
      break;
    case 4: {  // plasma
      float v = sinf(gx * 0.3f + bgA100) + sinf(y * 0.35f - bgA130) + sinf((gx + y) * 0.2f + bgA70);
      hsvToRgb((int)(v * 40 + bgH15), 255, BG_LEVEL, r, g, b);
      break;
    }
    case 5: {  // aurora: green to blue curtains that sway and breathe
      float w = sinf(gx * 0.22f + 2 * sinf(y * 0.18f + bgA50) + bgA30);
      float lvl = 0.45f + 0.55f * (0.5f + 0.5f * w) * (0.5f + 0.5f * w);   // never so dim that a digit loses a stroke
      hsvToRgb((int)(110 + 45 * sinf(gx * 0.07f - bgA11)), 255, (int)(BG_LEVEL * lvl), r, g, b);
      break;
    }
    case BG_SOLID: r = solR; g = solG; b = solB; break;
    default: r = g = b = 0;
  }
}
uint16_t ledOf[DH][DW];                     // chain index of each pixel
uint8_t spiBuf[4 + 4 * NLED + END_BYTES];

// 3 x 5 digits, as in the pattern firmware; and seven segments (bits a to g), index 10 = dash
const uint16_t DIGITS[10] = {
  0b111101101101111, 0b010110010010111, 0b111001111100111, 0b111001111001111,
  0b101101111001001, 0b111100111001111, 0b111100111101111, 0b111001001001001,
  0b111101111101111, 0b111101111001111};
const uint8_t SEG[11] = {0x3F, 0x06, 0x5B, 0x4F, 0x66, 0x6D, 0x7D, 0x07, 0x7F, 0x6F, 0x40};

// Chain order on one carrier, seen from the LED side: T0 to T2 along the bottom
// row left to right, T3 to T5 back along the middle row (turned 180 degrees),
// T6 to T8 along the top row left to right. Same as the pattern firmware.
void buildMap() {
  for (int p = 0; p < 2; p++)
    for (int y = 0; y < PW; y++)
      for (int x = 0; x < PW; x++) {
        int tc = x / 8, tr = y / 8, lx = x % 8, ly = y % 8, tile;
        if (tr == 2) tile = tc;
        else if (tr == 1) { tile = 3 + (2 - tc); lx = 7 - lx; ly = 7 - ly; }
        else tile = 6 + tc;
        if (MAP_VARIANT & 2) lx = 7 - lx;
        if (MAP_VARIANT & 4) ly = 7 - ly;
        int major = (MAP_VARIANT & 1) ? lx : ly;
        int minor = (MAP_VARIANT & 1) ? ly : lx;
        if ((MAP_VARIANT & 8) && (major & 1)) minor = 7 - minor;
        int first = leftPanelFirst ? p : 1 - p;
        ledOf[y][p * PW + x] = first * NP + tile * 64 + major * 8 + minor;
      }
}

// Pixels with a color of their own, whatever the digit color setting says: 0 none (the digit color), else an
// index into FIXED_COLOR. Used by the weather block's icon. Cleared with fb.
uint8_t fbFixed[DH][DW];
// New Year celebration (see drawCeleb): the rows from READER_Y down sparkle, each pixel with its own color,
// marked 255 in fbFixed. celebOn is true while the celebration is on the display; set by loop().
const int DZ_ROWS = DH - READER_Y;
uint8_t dz[DZ_ROWS][DW][3];
bool celebOn = false;
int celebYear = 2027;                       // the year the celebration shows. Set by loop()
bool celebFlash = false;                    // the digits flash (its first minute); steady after. Set by loop()
const uint8_t FIXED_COLOR[][3] = {{0, 0, 0}, {255, 180, 0}, {150, 190, 255}, {40, 110, 255}, {255, 255, 255}, {45, 57, 77}, {0, 0, 255}};   // -, sun or bolt, cloud, rain, snow or moon, night cloud (the cloud at 30 %), "Joining WiFi"

void dot(int x, int y) {
  if (x >= 0 && x < DW && y >= 0 && y < DH) fb[y][x] = 1;
}

// Text in the 3 x 5 font, each font pixel k x k, 1 column between characters.
// Digits, the letters A, P and M, '.' and ':' (one font pixel wide, rows 1 and 3), anything else is a dash.
// Returns the x after the last character.
int drawText(const char *s, int x0, int y0, int k) {
  for (; *s; s++) {
    if (*s == '.') {
      for (int a = 0; a < k; a++) for (int b = 0; b < k; b++) dot(x0 + a, y0 + 4 * k + b);
      x0 += k + 1;
      continue;
    }
    if (*s == ':') {
      for (int r = 1; r <= 3; r += 2)
        for (int a = 0; a < k; a++) for (int b = 0; b < k; b++) dot(x0 + a, y0 + r * k + b);
      x0 += k + 1;
      continue;
    }
    uint16_t bits = (*s >= '0' && *s <= '9') ? DIGITS[*s - '0'] :
                    *s == 'A' ? 0b010101111101101 : *s == 'P' ? 0b110101110100100 : *s == 'M' ? 0b101111111101101 : 0b000000111000000;
    for (int r = 0; r < 5; r++)
      for (int c = 0; c < 3; c++)
        if (bits & (1 << (14 - 3 * r - c)))
          for (int a = 0; a < k; a++) for (int b = 0; b < k; b++) dot(x0 + c * k + a, y0 + r * k + b);
    x0 += 3 * k + 1;
  }
  return x0;
}

// Seven-segment digit d (10 = dash), w x h pixels, strokes t thick; h - 3t must be even.
// With a bitmap font picked, digits and the dash at the time digits' size come from DIGIT_FONT.
void bigDigit(int d, int x0, int y0, int w, int h, int t) {
  if (fontActive > 0 && d <= 10 && w == TIME_W && h == TIME_H) {
    for (int y = 0; y < h; y++)
      for (int x = 0; x < w; x++)
        if (DIGIT_FONT[fontActive - 1][d][y] & (1 << (w - 1 - x))) dot(x0 + x, y0 + y);
    return;
  }
  int mid = (h - t) / 2, s = SEG[d];
  for (int y = 0; y < h; y++)
    for (int x = 0; x < w; x++) {
      bool on = ((s & 1) && y < t) || ((s & 8) && y >= h - t) || ((s & 64) && y >= mid && y < mid + t) ||
                ((s & 32) && x < t && y < mid + t) || ((s & 2) && x >= w - t && y < mid + t) ||
                ((s & 16) && x < t && y >= mid) || ((s & 4) && x >= w - t && y >= mid);
      if (on) dot(x0 + x, y0 + y);
    }
}

// ---- Digit transitions (Justin, 2026-12-05) ----
// How a digit changes, picked on the web page:
//   0 Instant   the digit just switches
//   1 Odometer  the old digit scrolls up and out of its cell while the new one comes up from below.
//               In Countdown mode the digits count down, so they roll the other way: out the bottom, in from the top
// Only digits that change move. A digit is a "slot": a rectangle of the face that drawFace() names on every
// draw (the four time digits, and the two small seconds digits in Clock mode). faceCommit() compares each
// slot of the new face with the face shown before, and starts a scroll in the ones that differ. Everything
// outside the slots (weather, AM/PM, reader number) switches at once. If the slots are not in the same
// places as on the last draw (mode changed, 12/24 hour changed), nothing scrolls.
// A digit that jumps by more than one (Reset on the stopwatch, a mode change) rolls through every number in
// between, like a real odometer wheel, the shorter way around: 8 to 0 rolls up through 9, 3 to 0 rolls down
// through 2 and 1. Five apart is a tie; it goes down to a lower number and up to a higher one. A jump is a redraw
// that a setting or button asked for (transJump); the once-a-second tick always moves one step, so 9 to 0 on
// a tick is one step and not a roll back through 8..1. Each extra number adds TRANS_STEP_MS to the roll.
// One frame takes about 37 ms to send (1152 LEDs at 1 MHz), so an 800 ms scroll gets about 21 frames.
const int N_TRANS = 2;
const char *TRANS_NAME[N_TRANS] = {"Instant", "Odometer"};
int transMode = 0;                          // set from the saved setting by loadConfig() and /trans
bool transDown = false;                     // true while the face counts down (Countdown mode); set by loop()
// Slowed 2026-12-06 from 450 and 120 (Justin): the page's picture of the display gets about 9 frames a
// second and could not follow a 450 ms scroll. 800 ms is about 7 of its frames, and still ends before the
// next second's tick.
const uint32_t TRANS_MS = 800;              // length of a scroll of one step
const uint32_t TRANS_STEP_MS = 200;         // added for each further number a jump rolls through
bool transJump = false;                     // this redraw was asked for, not a tick; set by loop()
const int MAX_SLOT = 6;
struct Slot {
  int8_t x, y, w, h, gap;                   // gap: dark rows between the old digit and the new one
  bool active;
  bool down;                                // this scroll rolls downward; fixed when the scroll starts
  uint32_t t0;
  int8_t val;                               // the digit shown, 0 to 9; anything else is a blank or a dash
  int8_t n;                                 // glyphs in the strip: 2 for one step
  uint32_t dur;                             // length of this scroll, ms
  uint16_t strip[10][TIME_H];               // the glyphs rolled through, old first, new last; bit w-1 is the left column
};
Slot slot[MAX_SLOT];
int nSlot = 0;
uint8_t tgt[DH][DW];                        // the face being moved to; fb is what is on the LEDs now
bool tgtValid = false;
// The band under the time digits (rows READER_Y down: reader number, or weather, seconds and AM/PM). When the
// mode changes to or from Clock the band's whole content changes, so the old content slides down out of the
// bottom and the new slides up in from the bottom, half of TRANS_MS each (Justin, 2026-12-07).
uint8_t tgtFixed[DH][DW];                   // fbFixed of the face being moved to
struct Band {
  bool active;
  uint32_t t0;
  uint8_t o[DZ_ROWS][DW], of[DZ_ROWS][DW];  // the old content and its fixed colors
  uint8_t w[DZ_ROWS][DW], wf[DZ_ROWS][DW];  // the new
} band;

void transReset() {
  tgtValid = false;
  band.active = false;
  for (int k = 0; k < MAX_SLOT; k++) slot[k].active = false;
}

bool transRunning() {
  for (int k = 0; k < nSlot; k++) if (slot[k].active) return true;
  return band.active;
}

// fb = the target face, with every scrolling slot drawn where it is at time now
void composeFrame(uint32_t now) {
  memcpy(fb, tgt, sizeof(fb));
  for (int k = 0; k < nSlot; k++) {
    Slot &s = slot[k];
    if (!s.active) continue;
    uint32_t el = now - s.t0;
    if (el >= s.dur) { s.active = false; continue; }
    int pitch = s.h + s.gap;                // rows from one glyph of the strip to the next
    int total = (s.n - 1) * pitch;
    float f = el / (float)s.dur;
    f = f * f * (3 - 2 * f);                // ease in and out
    int shift = (int)(f * total + 0.5f);
    for (int row = 0; row < s.h; row++) {
      // Rolling up, the strip is stacked downward from the old glyph and moves up past the cell. Rolling
      // down it is stacked upward and moves down, so count rows from the bottom of the cell instead.
      int u = (s.down ? s.h - 1 - row : row) + shift;
      int i = u / pitch, r = u % pitch;
      uint16_t bits = r < s.h ? s.strip[i][s.down ? s.h - 1 - r : r] : 0;
      for (int col = 0; col < s.w; col++) fb[s.y + row][s.x + col] = (bits >> (s.w - 1 - col)) & 1;
    }
  }
  if (band.active) {
    uint32_t el = now - band.t0, half = TRANS_MS / 2;
    bool done = el >= TRANS_MS, out = el < half;
    // rows the content is pushed down by: 0 to DZ_ROWS going out, DZ_ROWS back to 0 coming in
    int shift = done ? 0 : out ? (int)(el * DZ_ROWS / half) : DZ_ROWS - (int)((el - half) * DZ_ROWS / half);
    for (int r = 0; r < DZ_ROWS; r++)
      for (int x = 0; x < DW; x++) {
        int j = r - shift;
        fb[READER_Y + r][x] = j < 0 ? 0 : out ? band.o[j][x] : band.w[j][x];
        fbFixed[READER_Y + r][x] = j < 0 ? 0 : out ? band.of[j][x] : band.wf[j][x];
      }
    if (done) band.active = false;
  }
}

// fb holds a newly drawn face; rc[n] are its slots as {x, y, w, h, gap, digit}. Shows it, scrolling what changed.
void faceCommit(const int8_t (*rc)[6], int n) {
  uint32_t now = millis();
  if (n > MAX_SLOT) { Serial.printf("ERROR: %d digit slots, room for %d; the extra ones do not scroll\n", n, MAX_SLOT); n = MAX_SLOT; }
  int nWas = tgtValid ? nSlot : 0;
  // the number of slots changes only between Clock (six) and the other modes (four): slide the band
  if (tgtValid && transMode == 1 && n != nSlot) {
    memcpy(band.o, tgt[READER_Y], sizeof(band.o));
    memcpy(band.of, tgtFixed[READER_Y], sizeof(band.of));
    band.t0 = now;
    band.active = true;
  }
  if (band.active) {                          // also on a tick while it slides, so it ends on the current seconds
    memcpy(band.w, fb[READER_Y], sizeof(band.w));
    memcpy(band.wf, fbFixed[READER_Y], sizeof(band.wf));
  }
  nSlot = n;
  for (int k = 0; k < n; k++) {
    Slot &s = slot[k];
    // A slot scrolls when the face before had the same slot in the same place. Judged slot by slot, so the
    // four time digits still roll when the mode changes to or from Clock, whose face adds the two seconds
    // digits (Justin, 2026-12-07, provisionally).
    bool same = k < nWas && rc[k][0] == s.x && rc[k][1] == s.y && rc[k][2] == s.w && rc[k][3] == s.h;
    if (!same) { s.x = rc[k][0]; s.y = rc[k][1]; s.w = rc[k][2]; s.h = rc[k][3]; s.active = false; }
    s.gap = rc[k][4];
    int was = same ? s.val : -1;
    s.val = rc[k][5];
    if (!same || transMode != 1) { s.active = false; continue; }
    uint16_t o[TIME_H], w[TIME_H];
    bool diff = false;
    for (int row = 0; row < s.h; row++) {
      o[row] = w[row] = 0;
      for (int col = 0; col < s.w; col++) {
        o[row] = (o[row] << 1) | (tgt[s.y + row][s.x + col] ? 1 : 0);
        w[row] = (w[row] << 1) | (fb[s.y + row][s.x + col] ? 1 : 0);
      }
      diff = diff || o[row] != w[row];
    }
    if (diff) {                             // this digit changed: scroll from the one shown before
      int cnt = 2;
      bool down = transDown;
      if (transJump && was >= 0 && was <= 9 && s.val >= 0 && s.val <= 9 && was != s.val) {
        int up = (s.val - was + 10) % 10, dn = (was - s.val + 10) % 10;   // steps each way round the wheel
        down = dn < up || (dn == up && s.val < was);                     // a jump: the shorter way round
        cnt = (down ? dn : up) + 1;
      }
      memcpy(s.strip[0], o, sizeof(o));
      for (int i = 1; i < cnt - 1; i++) {   // draw each number between into the cell, and read it back
        int v = (was + (down ? -i : i) + 10) % 10;
        for (int row = 0; row < s.h; row++) for (int col = 0; col < s.w; col++) fb[s.y + row][s.x + col] = 0;
        if (s.h == TIME_H) bigDigit(v, s.x, s.y, TIME_W, TIME_H, TIME_T);
        else { char c[2] = {(char)('0' + v), 0}; drawText(c, s.x, s.y, 1); }
        for (int row = 0; row < s.h; row++) {
          uint16_t b = 0;
          for (int col = 0; col < s.w; col++) b = (b << 1) | (fb[s.y + row][s.x + col] ? 1 : 0);
          s.strip[i][row] = b;
        }
      }
      for (int row = 0; row < s.h; row++)   // the cell back to the new digit
        for (int col = 0; col < s.w; col++) fb[s.y + row][s.x + col] = (w[row] >> (s.w - 1 - col)) & 1;
      memcpy(s.strip[cnt - 1], w, sizeof(w));
      s.n = cnt;
      s.dur = TRANS_MS + (cnt - 2) * TRANS_STEP_MS;
      s.t0 = now;
      s.down = down;
      s.active = true;
    }
  }
  memcpy(tgt, fb, sizeof(fb));
  memcpy(tgtFixed, fbFixed, sizeof(fbFixed));
  tgtValid = true;
  composeFrame(now);
  showDisplay();
}

// The color of pixel (x, y) at time t, at full brightness: black if it is off, else its fixed color, the
// digit color pattern, or the plain color. showDisplay() dims it for the LEDs; the web page's picture of
// the display (/px) uses it as it is.
void pixelColor(int x, int y, int &r, int &g, int &b) {
  r = g = b = 0;                            // off pixels stay black: the digits are the mask
  if (!fb[y][x]) return;
  if (fbFixed[y][x] == 255) { const uint8_t *c = dz[y - READER_Y][x]; r = c[0]; g = c[1]; b = c[2]; }
  else if (fbFixed[y][x]) { const uint8_t *c = FIXED_COLOR[fbFixed[y][x]]; r = c[0]; g = c[1]; b = c[2]; }
  else if (bgActive) bgColor(x, y, r, g, b);
  else { r = colR; g = colG; b = colB; }
}

// Sends spiBuf, whose LED bytes the caller has filled, to the chain
volatile extern bool splashRun, joinRun;
void sendFrame(uint32_t hz = SPI_HZ) {
  if ((splashRun || joinRun) && get_core_num() == 0) return;   // the title scroll or "Joining WiFi" on the second core has the LEDs
  memset(spiBuf, 0x00, 4);
  memset(spiBuf + 4 + 4 * NLED, 0xFF, END_BYTES);
  static uint8_t out[sizeof(spiBuf)];       // transfer() may overwrite what it sends
  memcpy(out, spiBuf, sizeof(out));
  SPI1.beginTransaction(SPISettings(hz, MSBFIRST, SPI_MODE0));
  SPI1.transfer(out, nullptr, sizeof(out));
  SPI1.endTransaction();
}

void showDisplay() {
  bgTick();
  for (int y = 0; y < DH; y++)
    for (int x = 0; x < DW; x++) {
      uint8_t *q = spiBuf + 4 + 4 * ledOf[y][x];
      int r, g, b;
      pixelColor(x, y, r, g, b);
      r = r * scale / 255; g = g * scale / 255; b = b * scale / 255;
      q[0] = 0xE1;
      q[1] = b;
      q[2] = g;
      q[3] = r;
    }
  sendFrame();
}

// The address to open during setup: first two numbers on the left panel, last
// two on the right, in doubled 3 x 5 digits. Nothing crosses the gap.
void drawAddress(IPAddress ip) {
  transReset();
  memset(fb, 0, sizeof(fb));
  memset(fbFixed, 0, sizeof(fbFixed));
  char a[8];
  for (int k = 0; k < 4; k++) {
    snprintf(a, sizeof(a), k < 3 ? "%d." : "%d", ip[k]);
    drawText(a, (k / 2) * PW, (k % 2) * 12 + 1, 2);
  }
  showDisplay();
}

// The WiFi setup screen (a trial, Justin 2026-12-05: "see if we can read that over the pixels"): a QR code
// in white. Lit pixels are the code's light modules, off pixels its dark ones; the code is
// 21 x 21 at (1, 1) of the panel's 24 x 24 and the rest of the panel is lit as its quiet zone.
// One code at a time, always on the left panel (Justin 2026-12-09: "only show one QR code at a time...
// always on the left panel"): the code to join the access point, then the setup page code once a phone
// has joined. Replaces the address in digits, drawAddress(), which is kept in case the codes do not read
// through the frost and the cell walls.
void drawQr(const uint32_t *left, const uint32_t *right) {   // nullptr: that panel stays dark
  transReset();
  memset(fb, 0, sizeof(fb));
  memset(fbFixed, 0, sizeof(fbFixed));
  for (int p = 0; p < 2; p++) {
    const uint32_t *code = p == 0 ? left : right;
    if (!code) continue;
    for (int y = 0; y < PW; y++)
      for (int x = 0; x < PW; x++) {
        bool inCode = x >= 1 && x <= QR_N && y >= 1 && y <= QR_N;
        if (inCode && (code[y - 1] >> (QR_N - x)) & 1) continue;   // dark module
        fb[y][p * PW + x] = 1;
        fbFixed[y][p * PW + x] = 4;         // white
      }
  }
  showDisplay();
}
void drawSetupQr(bool page) { drawQr(page ? QR_PAGE : QR_JOIN, nullptr); }   // page: a phone has joined

// The page address at boot (Justin, 2026-12-06): once the WiFi has given an address, a QR code of
// HTTP://<address> is the first thing the panels show, and it stays for at least BOOT_QR_MS so a phone can
// scan it. It is on the left panel (Justin, 2026-12-06); the right panel is dark.
// The code is made here (qr_encode.h) because the address is not known until then. If it cannot be made,
// the address is shown in digits instead for the same time.
// Justin, 2026-12-24: "long delay... then flash the QR code, then on to running". The 10 s used to start before
// the time, the zone offset and the weather were fetched. Those calls block, for longer than 10 s on a slow day,
// so the code's time was used up before loop() ran. Now the code goes up once there is an address, is sent again
// before each of those calls, and its 10 s start when they are all done (holdBootQr()), with the page already
// being served. loop() fetches nothing while the code is up.
const uint32_t BOOT_QR_MS = 10000;
uint32_t bootQrUntilMs = 0;                 // 0: not showing
uint32_t qrBoot[QR_N];
bool qrBootOk = false;

void drawBootQr() {
  if (qrBootOk) drawQr(qrBoot, nullptr);
  else drawAddress(WiFi.localIP());
}

void startBootQr() {
  char url[40];
  snprintf(url, sizeof(url), "HTTP://%s", WiFi.localIP().toString().c_str());
  qrBootOk = qrEncode(url, qrBoot);
  if (qrBootOk) Serial.printf("boot: showing the page code for %s\n", url);
  else Serial.printf("ERROR: could not make a QR code for '%s'; showing the address in digits instead\n", url);
  drawBootQr();
}

void holdBootQr() {                         // everything slow is done: from here the code stays for BOOT_QR_MS
  bootQrUntilMs = millis() + BOOT_QR_MS;
  if (bootQrUntilMs == 0) bootQrUntilMs = 1;
  drawBootQr();
  Serial.printf("boot: page code up for %lu s more, %.1f s after power-up\n", (unsigned long)(BOOT_QR_MS / 1000), millis() / 1000.0f);
}

// "Joining / WiFi / ..." on the left panel, in the title's pure blue and as bright as the title (Justin 2026-12-24: "never let the clock go blank on start up..
// if the scroll is complete, fixed text"). It shows from the end of the title scroll until the clock has joined.
const char *JOINING[PW] = {
  "..#.....#.....#.........",
  "..#.....................",
  "..#..#..#.##..#.##...##.",
  "..#.#.#.#.#.#.#.#.#.#.#.",
  "#.#.#.#.#.#.#.#.#.#.#.#.",
  ".#...#..#.#.#.#.#.#..##.",
  "......................#.",
  "....................##..",
  ".....#...#.#.###.#......",
  ".....#...#...#..........",
  ".....#.#.#.#.##..#......",
  ".....#.#.#.#.#...#......",
  ".....##.##.#.#...#......",
  ".....#...#.#.#...#......",
  "........................",
  "........................",
  "........................",
  "........................",
  "........................",
  "........................",
  "........................",
  "........................",
  "........................",
  "........................",
};
uint32_t joinTestUntilMs = 0;               // serial "j N": show it for N seconds without leaving WiFi

uint32_t qrTestUntilMs = 0;                 // serial "q N": show the setup codes for N seconds without leaving WiFi

// New Year celebration (Justin, 2026-12-07): from midnight, for CELEB_S, the four time digits show the new
// year (2027: 20 on the hours, 27 on the minutes), flashing for the first FLASH_S and steady after that (flashing for
// the whole half hour was "pretty harsh"), and the rows under them sparkle like confetti: each frame a few pixels light in a
// random color or white and the rest fade. No reader number meanwhile. Called every CELEB_FRAME_MS by loop().
const uint32_t CELEB_FRAME_MS = 60;         // leaves time between frames for the web page
const uint32_t CELEB_FLASH_MS = 1000, CELEB_FLASH_ON_MS = 650;
void drawCeleb(uint32_t ms) {
  transReset();                             // no scrolling into or out of this face
  memset(fb, 0, sizeof(fb));
  memset(fbFixed, 0, sizeof(fbFixed));
  if (!celebFlash || ms % CELEB_FLASH_MS < CELEB_FLASH_ON_MS) {
    const int d[4] = {celebYear / 1000 % 10, celebYear / 100 % 10, celebYear / 10 % 10, celebYear % 10};
    for (int k = 0; k < 4; k++) bigDigit(d[k], (k / 2) * PW + (k % 2) * (TIME_W + 2), 0, TIME_W, TIME_H, TIME_T);
  }
  for (int y = 0; y < DZ_ROWS; y++)
    for (int x = 0; x < DW; x++) {
      uint8_t *c = dz[y][x];
      if (random(100) < 8) {
        int r, g, b;
        hsvToRgb(random(256), random(4) ? 255 : 0, 255, r, g, b);   // one in four is white
        c[0] = r; c[1] = g; c[2] = b;
      } else { c[0] = c[0] * 3 / 5; c[1] = c[1] * 3 / 5; c[2] = c[2] * 3 / 5; }
      if (c[0] > 8 || c[1] > 8 || c[2] > 8) { fb[READER_Y + y][x] = 1; fbFixed[READER_Y + y][x] = 255; }
    }
  showDisplay();
}

// hh < 0: no time yet, dashes.
// ss < 0 (the default): the reader number on the small row. ss >= 0 is Clock mode (Justin, 2026-12-05): no
// reader number; a small colon and the seconds, two small digits, centered under the minutes. ss == 100: Clock mode with no
// time yet, the small row stays empty.
// ampm: -1 is the 24 hour clock and every other mode. 0 (AM) or 1 (PM) is Clock mode with 12 hour time
// (Justin, 2026-12-05): hh is then 1 to 12 and is drawn without a leading zero, the small row gets "AM" or
// "PM" on the last 7 columns, and the seconds sit 3 columns left of center to leave room for it.
void drawFace(int hh, int mm, int reader, int ss = -1, int ampm = -1) {
  memset(fb, 0, sizeof(fb));
  memset(fbFixed, 0, sizeof(fbFixed));
  int d[4] = {10, 10, 10, 10};
  if (hh >= 0) { d[0] = hh / 10; d[1] = hh % 10; d[2] = mm / 10; d[3] = mm % 10; }
  if (ampm >= 0 && hh >= 0 && hh < 10) d[0] = -1;   // 12 hour time: no leading zero
  int8_t rc[MAX_SLOT][6];                   // the digits that may scroll, see faceCommit()
  int n = 0;
  for (int k = 0; k < 4; k++) {
    int x0 = (k / 2) * PW + (k % 2) * (TIME_W + 2);
    if (d[k] >= 0) bigDigit(d[k], x0, 0, TIME_W, TIME_H, TIME_T);
    rc[n][0] = x0; rc[n][1] = 0; rc[n][2] = TIME_W; rc[n][3] = TIME_H; rc[n][4] = 3; rc[n][5] = d[k];
    n++;
  }
  char r[8];
  if (ss < 0) {
    snprintf(r, sizeof(r), "%d", reader);
    drawText(r, PW, READER_Y, 1);             // flush left on the right panel, next to the engraved label
  } else if (ss < 60) {
    drawWeather();                            // under the hours; nothing when off or there is no fresh reading
    snprintf(r, sizeof(r), ":%02d", ss);
    // the minutes are 24 columns wide; colon, gap and two small digits are 9: 7 dark columns left, 8 right
    int sx = PW + (2 * TIME_W + 2 - 9) / 2 - (ampm >= 0 ? 3 : 0);
    drawText(r, sx, READER_Y, 1);
    for (int k = 0; k < 2; k++) {           // the two seconds digits, after the colon and its gap
      rc[n][0] = sx + 2 + 4 * k; rc[n][1] = READER_Y; rc[n][2] = 3; rc[n][3] = 5; rc[n][4] = 1; rc[n][5] = k ? ss % 10 : ss / 10;
      n++;
    }
    if (ampm >= 0) drawText(ampm ? "PM" : "AM", DW - 7, READER_Y, 1);
  }
  faceCommit(rc, n);
}

const char *HOST_NAME = "readingclock";
const char *OFFSET_URL = "https://www.wyolum.com/utc_offset/utc_offset.py?dev_type=reading_clock";
const uint32_t JOIN_MS = 30000;             // how long to try the saved network
const uint32_t AP_RETRY_MS = 180000;        // access point lifetime when credentials exist and nothing is running yet
const uint32_t AP_ALONE_MS = 120000;        // setup codes with no phone on the access point: then run without WiFi
const uint32_t NTP_WAIT_MS = 30000;
const uint32_t OFFSET_REFRESH_MS = 86400000UL;  // fetch the offset again once a day (Justin, 2026-12-05: "once a day and on boot"; was hourly)
const uint32_t OFFSET_RETRY_MS = 30000;     // after a failed fetch
const int READER_MAX = 999;
const int64_t ERA_S = 4294967296LL;         // 2^32 s: how far the 32 bit network time reaches, see nowS()

// Saved settings. MAGIC changes whenever this layout does.
const uint32_t MAGIC = 0x52434C32;          // "RCL2"
struct Config {
  uint32_t magic;
  char ssid[33];
  char pass[64];
  int32_t reader;
  int32_t offsetS;                          // last good UTC offset from WyoLum, seconds
  int32_t manualOffsetS;                    // offset picked on the page, seconds
  uint8_t tzAuto;                           // 1: use offsetS, 0: use manualOffsetS
  uint8_t mode;                             // 0 clock, 1 stopwatch, 2 countdown to KICKOFF
  uint8_t swRunning;
  uint8_t swEpochBasis;                     // 1: swStartS is UTC seconds, 0: seconds since this power-up
  uint32_t swAccumS;                        // stopwatch seconds counted before the last start
  uint32_t swStartS;                        // when it was last started: the low 32 bits of the seconds. Enough, as
                                            // only its difference from now is used, and that is right mod 2^32
  uint8_t bg;                               // pattern behind the digits, index into BG_NAME. Added 2026-12-04 at the
                                            // end without a new MAGIC, so saved WiFi settings survive; loadConfig
                                            // treats a value out of range (never written) as 0
  uint8_t swStopped;                        // 1: ended with Stop, so the next Start begins at zero. Added 2026-12-05
                                            // the same way, in what was padding; anything but 1 reads as 0
  // Brightness, added 2026-12-05, also without a new MAGIC. dimMagic tells written values from flash that
  // never held them; loadConfig puts in the defaults when it is missing.
  uint8_t dimMagic;                         // DIM_MAGIC once the five below are real
  uint8_t dimDay, dimNight;                 // levels, 1 to 100 percent of scale 255
  uint8_t nightFrom, nightTo;               // night is from nightFrom:00 up to nightTo:00 local, hours 0 to 23;
                                            // the same hour twice means no night
  uint8_t nightAuto;                        // 1: use dimNight during the night hours (Clock mode only)
  uint8_t font;                             // time digit font, index into FONT_NAME. Added 2026-12-05, again at the
                                            // end without a new MAGIC; out of range (never written) reads as 0
  // The Solid digit color, added 2026-12-05 the same way. solMagic tells a saved color from flash that never held one.
  uint8_t solMagic;                         // SOL_MAGIC once the three below are real
  uint8_t solR, solG, solB;
  // Weather, added 2026-12-05 the same way. wxMagic tells saved values from flash that never held them.
  uint8_t wxMagic;                          // WX_MAGIC once the ones below are real
  uint8_t wxOn;                             // 1: show the weather block in Clock mode
  uint8_t wxUnitC;                          // 1: Celsius, 0: Fahrenheit
  uint8_t wxManual;                         // 1: use wxLat100 / wxLon100, 0: the place in the WyoLum reply
  int16_t wxLat100, wxLon100;               // manual place, hundredths of a degree
  uint8_t hour12;                           // 1: Clock mode shows 12 hour time with AM/PM. Added 2026-12-05 at the end
                                            // without a new MAGIC; anything but 1 (never written) reads as 0, 24 hour
  uint8_t trans;                            // digit transition, index into TRANS_NAME. Added 2026-12-05 the same way;
                                            // out of range (never written) reads as 0, Instant
  uint8_t kickDone;                         // 1 once the countdown has started the reading timer (2027). Added 2026-12-07
                                            // the same way; anything but 1 reads as 0
  uint8_t wifiOnly;                         // 1: never run without WiFi by itself; the setup codes stay until someone
                                            // acts (Justin 2026-12-09: "WiFi Only... remember the choice"). Added
                                            // 2026-12-09 the same way; anything but 1 reads as 0
};
static_assert(sizeof(Config) <= 256, "Config must fit the 256 bytes given to EEPROM.begin()");
const uint8_t DIM_MAGIC = 0xD1;
const uint8_t SOL_MAGIC = 0x5C;
const uint8_t WX_MAGIC = 0x57;
const int DIM_DAY_DEFAULT = 38, DIM_NIGHT_DEFAULT = 10, NIGHT_FROM_DEFAULT = 22, NIGHT_TO_DEFAULT = 7;
Config cfg;

WebServer server(80);
DNSServer dns;
bool apMode = false, timeOk = false, offsetOk = false;
// Running without a network (Justin, 2026-12-07, for the day there is no WiFi to join): picked on the setup
// page. The access point stays up and serves the control page; the time and the UTC offset come from the
// phone or computer that pressed the button. No clock chip: the time drifts with the Pico's crystal and is
// lost in a power cut. Until the next restart. Nothing about it is saved.
bool offline = false;
int32_t offlineOffS = 0;
uint32_t lastPrint = 0;                     // millis of the last once-a-second update
uint32_t apStart = 0, apAloneMs = 0, nextOffsetMs = 0;

Config cfgBeforeTest;

// ---- Weather block (Justin, 2026-12-05) ----
// Clock mode only: a 7 x 5 icon and the temperature in the small font, under the hours, on the rows of the
// engraved "Now Reading:" label (he tried it on the panel: the label does not get in the way).
// Reading: Open-Meteo's current temperature, weather code and day/night for a latitude and longitude. No key.
// The place is sent to api.open-meteo.com to two decimals. Place: the latitude and longitude in the WyoLum
// reply, which come from the internet address, so they are good to the city at best and can be a wrong
// city; the page shows the place and takes one by hand. Fetched only in Clock mode with the block on, every
// WX_REFRESH_S; a reading older than WX_STALE_S is not shown.
const long WX_REFRESH_S = 20 * 60, WX_RETRY_S = 2 * 60, WX_STALE_S = 2 * 3600;
bool wxOk = false;                          // a reading has been fetched since power-up (it may be stale)
int64_t wxAtS = 0, wxNextS = 0;             // when it was fetched; when to fetch next (0: as soon as possible)
int wxTempC10 = 0, wxIcon = -1;             // tenths of a degree C; index into WX_ICON, -1 none
bool locOk = false;                         // the WyoLum reply gave a place since power-up
float locLat = 0, locLon = 0;
char locPlace[64] = "";                     // "city, region" from the same reply, for the page

const int N_WX_ICON = 9;
const char *WX_NAME[N_WX_ICON] = {"clear", "clear night", "partly cloudy", "cloudy", "fog", "rain", "snow", "thunderstorm", "partly cloudy night"};
// Y sun or lightning; W cloud; R rain; S snow or the moon (white); w night cloud, dark so the moon stands out
const char *WX_ICON[N_WX_ICON][5] = {
  {"..YYY..", ".YYYYY.", ".YYYYY.", ".YYYYY.", "..YYY.."},
  {"..SSS..", ".SS....", ".SS....", ".SS....", "..SSS.."},   // Justin's, 2026-12-05: the moon in white
  {".YY....", "YYYWW..", "YYWWWW.", ".WWWWWW", ".WWWWWW"},
  {".......", "...WWW.", ".WWWWWW", "WWWWWWW", "WWWWWWW"},   // Justin's, 2026-12-05
  {"WWWWWWW", ".......", "WWWWWWW", ".......", "WWWWWWW"},
  {"..WWW..", ".WWWWW.", "WWWWWWW", ".R.R.R.", "R.R.R.."},
  {"..WWW..", ".WWWWW.", "WWWWWWW", ".S.S.S.", "S.S.S.S"},
  {"..WWW..", ".WWWWW.", "WWWYWWW", "..YY...", "..Y...."},
  {".SS....", "SSSww..", "SSwwww.", ".wwwwww", ".wwwwww"},   // Justin's, 2026-12-08: the moon behind the cloud
};

// WMO weather code, as Open-Meteo gives it, to an icon; -1 for a code not in the table
int wxIconOf(int code, bool day) {
  if (code == 0) return day ? 0 : 1;
  if (code == 1 || code == 2) return day ? 2 : 8;
  if (code == 3) return 3;
  if (code == 45 || code == 48) return 4;
  if ((code >= 51 && code <= 67) || (code >= 80 && code <= 82)) return 5;
  if ((code >= 71 && code <= 77) || code == 85 || code == 86) return 6;
  if (code >= 95 && code <= 99) return 7;
  return -1;
}

bool wxHavePlace() { return cfg.wxManual || locOk; }
float wxLat() { return cfg.wxManual ? cfg.wxLat100 / 100.0f : locLat; }
float wxLon() { return cfg.wxManual ? cfg.wxLon100 / 100.0f : locLon; }
// serial "i N T": show icon N with T degrees in Clock mode whatever the real reading is; -1 is no test
int wxTestIcon = -1, wxTestTemp = 0;
bool wxFresh() { return wxOk && nowS() - wxAtS <= WX_STALE_S; }
// whole degrees in the unit picked on the page
int wxTempShown() {
  if (wxTestIcon >= 0) return wxTestTemp;
  int t10 = cfg.wxUnitC ? wxTempC10 : wxTempC10 * 9 / 5 + 320;
  return (t10 >= 0 ? t10 + 5 : t10 - 5) / 10;
}

void saveConfig() {
  cfg.magic = MAGIC;
  EEPROM.put(0, cfg);
  if (!EEPROM.commit()) Serial.println("ERROR: could not write settings to flash");
}

void loadConfig() {
  EEPROM.begin(256);
  EEPROM.get(0, cfg);
  if (cfg.magic != MAGIC) {
    memset(&cfg, 0, sizeof(cfg));
    cfg.reader = 1;
    cfg.tzAuto = 1;
    Serial.println("no saved settings");
  }
  if (cfg.bg >= N_BG || cfg.bg == 0) cfg.bg = BG_SOLID;
  if (cfg.mode > 2) cfg.mode = 0;
  if (cfg.swStopped != 1) cfg.swStopped = 0;
  if (cfg.font >= N_FONT) cfg.font = 0;
  if (cfg.hour12 != 1) cfg.hour12 = 0;
  if (cfg.trans >= N_TRANS) cfg.trans = 0;
  if (cfg.kickDone != 1) cfg.kickDone = 0;
  if (cfg.wifiOnly != 1) cfg.wifiOnly = 0;
  transMode = cfg.trans;
  if (cfg.solMagic != SOL_MAGIC) {            // never picked: white
    cfg.solMagic = SOL_MAGIC;
    cfg.solR = cfg.solG = cfg.solB = 255;
  }
  solR = cfg.solR; solG = cfg.solG; solB = cfg.solB;
  if (cfg.wxMagic != WX_MAGIC || cfg.wxOn > 1 || cfg.wxUnitC > 1 || cfg.wxManual > 1 ||
      cfg.wxLat100 < -9000 || cfg.wxLat100 > 9000 || cfg.wxLon100 < -18000 || cfg.wxLon100 > 18000) {
    if (cfg.wxMagic == WX_MAGIC) Serial.println("ERROR: saved weather settings are out of range; back to the defaults");
    cfg.wxMagic = WX_MAGIC;
    cfg.wxOn = 1;                             // on, Fahrenheit, place from the WyoLum reply
    cfg.wxUnitC = 0;
    cfg.wxManual = 0;
    cfg.wxLat100 = cfg.wxLon100 = 0;
  }
  if (cfg.dimMagic != DIM_MAGIC || cfg.dimDay < 1 || cfg.dimDay > 100 || cfg.dimNight < 1 || cfg.dimNight > 100 ||
      cfg.nightFrom > 23 || cfg.nightTo > 23 || cfg.nightAuto > 1) {
    if (cfg.dimMagic == DIM_MAGIC) Serial.println("ERROR: saved brightness settings are out of range; back to the defaults");
    cfg.dimMagic = DIM_MAGIC;
    cfg.dimDay = DIM_DAY_DEFAULT;             // 38 % of 255 = 96, the fixed level before this setting existed
    cfg.dimNight = DIM_NIGHT_DEFAULT;
    cfg.nightFrom = NIGHT_FROM_DEFAULT;
    cfg.nightTo = NIGHT_TO_DEFAULT;
    cfg.nightAuto = 1;
  }
  if (cfg.swRunning && !cfg.swEpochBasis) {
    // started before the network time was known, then power was lost: the start moment is gone
    cfg.swRunning = 0;
    Serial.printf("ERROR: the stopwatch was running without network time when power was lost; "
                  "paused at %lu s, the time since its last start is lost\n", (unsigned long)cfg.swAccumS);
  }
  cfg.ssid[sizeof(cfg.ssid) - 1] = 0;
  cfg.pass[sizeof(cfg.pass) - 1] = 0;
}

String htmlEscape(const String &s) {
  String o;
  for (unsigned i = 0; i < s.length(); i++) {
    char c = s[i];
    if (c == '&') o += "&amp;";
    else if (c == '<') o += "&lt;";
    else if (c == '>') o += "&gt;";
    else if (c == '"') o += "&quot;";
    else o += c;
  }
  return o;
}

#define BUILD_STAMP __DATE__ " " __TIME__      // when this firmware was compiled; on the page and on serial at power-up
const char PAGE_HEAD[] =
  "<!doctype html><html><head><meta name=viewport content='width=device-width,initial-scale=1'>"
  "<title>Reading clock</title><style>body{font-family:sans-serif;max-width:22em;margin:1em auto;padding:0 1em;"
  "text-align:center}input,button{font-size:1.4em;padding:.4em;margin:.3em 0;width:100%;box-sizing:border-box}"
  ".n{font-size:5em;margin:.2em 0}.row{display:flex;gap:.5em}</style></head><body>";

// ---------- access point: ask for the WiFi name and password ----------
// The browser's own time and UTC offset, put into a form's hidden fields as it is sent
const char *DEV_FIELDS = "<input type=hidden name=off><input type=hidden name=epoch>";
const char *DEV_FILL = "this.off.value=-new Date().getTimezoneOffset();this.epoch.value=Math.round(Date.now()/1000)";

void handleWifiForm() {
  String s = PAGE_HEAD;
  s += "<h2>Reading clock WiFi</h2><form method=post action=/save>"
       "<input name=ssid placeholder='WiFi name' maxlength=32 value=\"" + htmlEscape(cfg.ssid) + "\">"
       "<input name=pass type=password placeholder='Password' maxlength=63>"
       "<button>Save and restart</button></form>";
  if (!offline)
    s += String("<h2>Or run without WiFi</h2><form method=post action=/offline onsubmit=\"") + DEV_FILL + "\">" + DEV_FIELDS +
         "<button>Run without WiFi</button></form><p style='color:#888'>The clock takes the time from this phone or computer and "
         "runs by itself. This page stays reachable by joining the clock's own network, " + AP_NAME + ". The time drifts a little, "
         "and is lost when the power goes off: then press this again.</p>";
  s += "</body></html>";
  server.send(200, "text/html", s);
}

// "/" and every unknown address while the access point is up: the WiFi form, or the control page when the
// clock runs without a network
void handleSetupPage() {
  if (offline) handleReaderPage();
  else handleWifiForm();
}

// Reads the off and epoch fields a browser sent. Answers 400 and returns false when they are not usable.
bool deviceTime(long &m, unsigned long long &e) {
  char *end1, *end2;
  String so = server.arg("off"), se = server.arg("epoch");
  m = strtol(so.c_str(), &end1, 10);
  e = strtoull(se.c_str(), &end2, 10);
  if (so.length() == 0 || *end1 || m < -720 || m > 840 || m % 15 != 0) {
    server.send(400, "text/plain", "ERROR: the device sent no usable UTC offset (minutes, -720 to 840, a multiple of 15)");
    return false;
  }
  // the same window nowS() reads times in: from a day before this firmware was built, for 2^32 s (136 years)
  if (se.length() == 0 || *end2 || e < (unsigned long long)buildS() || e >= (unsigned long long)(buildS() + ERA_S)) {
    server.send(400, "text/plain", "ERROR: the device sent no usable time (seconds since 1970, from this firmware's build date to 136 years after it)");
    return false;
  }
  return true;
}

void setTimeFrom(unsigned long long e, long m) {
  struct timeval tv = {(time_t)e, 0};
  settimeofday(&tv, nullptr);
  offlineOffS = m * 60;
  if (!timeOk) { timeOk = true; swRebase(); }
  Serial.printf("no network: time set from the page's device, %llu s since 1970, offset %+ld s\n", e, m * 60);
}

// Leaves the setup screen without a network. Pressed on the setup page (the time comes with it), or by itself
// after AP_ALONE_MS with no phone (no time then: dashes until a phone gives it).
void startOffline() {
  if (offline) return;
  offline = true;
  apMode = false;                             // the display and the page act as the clock; the access point stays up
  clockRoutes();
  lastPrint = 0;
  Serial.println("running without a network until the next restart; the page is at http://192.168.42.1 on the clock's own access point");
}

void handleOffline() {
  long m;
  unsigned long long e;
  if (!deviceTime(m, e)) return;
  setTimeFrom(e, m);
  startOffline();
  lastPrint = 0;
  redirectHome();
}

void handleSave() {
  String ssid = server.arg("ssid"), pass = server.arg("pass");
  if (ssid.length() == 0 || ssid.length() > 32 || pass.length() > 63) {
    server.send(400, "text/plain", "ERROR: WiFi name must be 1 to 32 characters, password at most 63");
    return;
  }
  strlcpy(cfg.ssid, ssid.c_str(), sizeof(cfg.ssid));
  strlcpy(cfg.pass, pass.c_str(), sizeof(cfg.pass));
  saveConfig();
  server.send(200, "text/html", String(PAGE_HEAD) + "<h2>Saved</h2><p>The clock is restarting and will join <b>" +
              htmlEscape(ssid) + "</b>.</p></body></html>");
  Serial.printf("saved WiFi '%s', restarting\n", cfg.ssid);
  delay(1500);
  rp2040.reboot();
}

void startAccessPoint() {
  apMode = true;
  apStart = millis();
  apAloneMs = apStart;
  drawSetupQr(false);                       // before the access point is up, so the panels are not dark meanwhile
  WiFi.mode(WIFI_AP);
  if (!WiFi.softAP(AP_NAME)) Serial.println("ERROR: could not start the access point");
  delay(500);
  dns.start(53, "*", WiFi.softAPIP());      // every name leads here, so phones show the page
  server.on("/", handleSetupPage);
  server.on("/save", HTTP_POST, handleSave);
  server.on("/offline", HTTP_POST, handleOffline);
  server.on("/wifi", handleWifiForm);
  server.onNotFound(handleSetupPage);
  server.begin();
  Serial.printf("access point '%s' up, open http://%s\n", AP_NAME, WiFi.softAPIP().toString().c_str());
  drawSetupQr(false);
}

// ---------- time helpers ----------
// Whole seconds since power-up, from the 64 bit counter: millis() / 1000 would wrap after 49.7 days
uint32_t upS() { return (uint32_t)(time_us_64() / 1000000ULL); }

// Seconds since 1970 in 64 bits (2026-12-09, the hundred year clock). All the time math below uses nowS().
// The network time code (lwIP SNTP) keeps only 32 bits of seconds: it gives the core (NTP seconds - 2208988800)
// mod 2^32, which is the low 32 bits of the seconds since 1970 in every NTP era, since an NTP era is 2^32 s
// long too. So neither the NTP rollover of 2036-02-07 nor the half-era mark of 2104 changes those 32 bits,
// and the only thing missing is the high part: after 2106-02-07 06:28:16 UTC the core's clock restarts at
// 1970. nowS() puts the high part back by taking the one moment with those low 32 bits that lies in the
// 2^32 s (136 years) starting a day before this firmware was built. A clock set from a phone or computer
// (64 bits from the start) reads the same through it.
// Jan 1, 00:00 of a year, read as local time, in seconds since 1970
int64_t yearStartS(int y) { return (365LL * (y - 1970) + (y - 1) / 4 - (y - 1) / 100 + (y - 1) / 400 - 477) * 86400LL; }
// When this firmware was compiled, less a day (the compiler's date is the builder's local time), since 1970
int64_t buildS() {
  static int64_t b = 0;
  if (b) return b;
  const char *d = __DATE__, *t = __TIME__;  // "Dec  9 2026", "07:15:02"
  const char *MON = "JanFebMarAprMayJunJulAugSepOctNovDec";
  const int CUM[12] = {0, 31, 59, 90, 120, 151, 181, 212, 243, 273, 304, 334};
  int mon = 0;
  while (mon < 12 && strncmp(d, MON + 3 * mon, 3) != 0) mon++;
  int day = atoi(d + 4), y = atoi(d + 7);
  if (mon == 12 || day < 1 || day > 31 || y < 2026) {
    Serial.printf("ERROR: cannot read the build date '%s'; dates are read as 2026-12-08 or later\n", d);
    b = 1796688000LL;                       // 2026-12-08T00:00:00Z
    return b;
  }
  bool leap = (y % 4 == 0 && y % 100 != 0) || y % 400 == 0;
  b = yearStartS(y) + (CUM[mon] + (leap && mon > 1 ? 1 : 0) + day - 1) * 86400LL + atoi(t) * 3600L + atoi(t + 3) * 60L + atoi(t + 6) - 86400LL;
  return b;
}
// The moment in [buildS(), buildS() + 2^32 s) whose seconds since 1970 end in these 32 bits
int64_t unfoldS(uint32_t lo) { return buildS() + (uint32_t)(lo - (uint32_t)buildS()); }
int64_t nowS() { return unfoldS((uint32_t)time(nullptr)); }
// Has anything set the clock since power-up? The core keeps the time as the microseconds since power-up plus
// an offset that is 0 until the network time or a phone sets it, so until then the time is the uptime. (After
// 2106 a size test like "later than 2020" no longer works on the 32 bits the network time gives.) It would
// misread only if the clock was set within 2 s of a multiple of 2^32 s since 1970, counted from its power-up.
bool clockSet() {
  struct timeval tv;
  gettimeofday(&tv, nullptr);
  int64_t d = (int64_t)tv.tv_sec - (int64_t)(time_us_64() / 1000000ULL);
  return d > 2 || d < -2;
}
int32_t activeOffset() { return offline ? offlineOffS : cfg.tzAuto ? cfg.offsetS : cfg.manualOffsetS; }

// Stopwatch seconds so far. False while it is running on a start time that
// needs the network time and there is none yet (just after a power cut).
bool swElapsed(uint32_t &out) {
  out = cfg.swAccumS;
  if (!cfg.swRunning) return true;
  if (cfg.swEpochBasis) {
    if (!timeOk) return false;
    out += (uint32_t)nowS() - cfg.swStartS;   // the low 32 bits of both: the difference is right across 2106 too
  } else {
    out += upS() - cfg.swStartS;
  }
  return true;
}

// Called once when the network time first arrives: a stopwatch started on the
// power-up counter is moved onto real time, so it survives a power cut.
void swRebase() {
  if (cfg.swRunning && !cfg.swEpochBasis) {
    cfg.swStartS = (uint32_t)nowS() - (upS() - cfg.swStartS);
    cfg.swEpochBasis = 1;
    saveConfig();
  }
}

// Countdown (Justin, 2026-12-07): the New Year countdown, every year, in three parts:
//   0  the time left until the next Jan 1, 00:00 local time (the clock's active UTC offset); for 2027 alone,
//      00:00 Chicago time instead, whatever the offset is set to
//   1  from that midnight for CELEB_S: the celebration, see drawCeleb(); then part 0 again for the next year
//   2  2027 only: after the celebration, the time left to the reading, which extends the New Year's Eve
//      party. It starts at 2027-01-01 01:00:00 Chicago time, UTC-06:00 = 2027-01-01T07:00:00Z = 1798786800,
//      a fixed moment that the time zone setting does not move. At that moment the countdown starts the
//      stopwatch as the reading timer, once (cfg.kickDone), and up to KICKOFF_LATE_S late after a power cut.
const int64_t KICKOFF_UTC_S = 1798786800LL;
const int64_t KICKOFF_LATE_S = 7LL * 86400;
const int64_t NY2027_UTC_S = KICKOFF_UTC_S - 3600;   // midnight in Chicago, 2027-01-01T06:00:00Z
const long CELEB_S = 1800, FLASH_S = 60;
// Tests, from serial: a stand-in midnight (n N, y N) and a stand-in start of the reading (y N, k N), UTC seconds, 0 = real
int64_t testMidS = 0, kickoffTestS = 0;
int testYear = 0;                           // the year the stand-in midnight begins
const long TEST_CELEB_S = 20, TEST_FLASH_S = 8, TEST_GAP_S = 40;
bool testFlipped = false;                   // a test kickoff has happened; cfgBeforeTest holds what it replaced

int64_t kickoffUtc() { return kickoffTestS ? kickoffTestS : KICKOFF_UTC_S; }

// The two numbers the display shows for rem seconds left (rem > 0): days and hours while a day or more is
// left, hours and minutes inside the last day, minutes and seconds inside the last hour.
void cdFace(long rem, int &a, int &b) {
  // 100 days or more (Justin, 2026-12-07): the days alone on all four digits, 0364, no hours. Two digits
  // of days would read 64 on Jan 2. The longest countdown is 366 days.
  if (rem >= 100L * 86400) { a = rem / 86400 / 100; b = rem / 86400 % 100; }
  else if (rem >= 86400) { a = rem / 86400; b = rem / 3600 % 24; }
  else if (rem >= 3600) { a = rem / 3600; b = rem / 60 % 60; }
  else { a = rem / 60; b = rem % 60; }
}

// Where the countdown is right now (struct Cd, near the top of the file). Needs the network time (timeOk).
// serial "t N": the countdown alone reads the time shifted so that local midnight, 2028-01-01, is N s away
// when the command is given. The time zone setting cannot do this: it moves hours, not weeks, and until
// the 2027 celebration is over the countdown is pinned to Chicago's midnight whatever the zone. 0: no test.
int64_t cdShiftS = 0;
Cd cdNow() {
  Cd c = {};
  int64_t now = nowS() + cdShiftS;          // seconds since 1970 in 64 bits, as is everything below
  bool pending = kickoffTestS ? true : (!cfg.kickDone && now < KICKOFF_UTC_S + KICKOFF_LATE_S);
  int64_t kick = kickoffUtc();
  if (pending && now >= kick) { c.kick = true; c.left = (long)(now - kick); return c; }
  // this local year: how far in, and how long to the next
  time_t local = (time_t)(now + activeOffset());
  struct tm tm;
  gmtime_r(&local, &tm);
  int year = tm.tm_year + 1900;
  long since = tm.tm_yday * 86400L + tm.tm_hour * 3600L + tm.tm_min * 60L + tm.tm_sec;
  bool leap = (year % 4 == 0 && year % 100 != 0) || year % 400 == 0;
  long toNext = (leap ? 366L : 365L) * 86400L - since;
  long celeb = CELEB_S, flash = FLASH_S;
  // 2027 is the reading's year and belongs to Chicago (Justin, 2026-12-07): its midnight is NY2027_UTC_S
  // whatever the time zone setting. Every other year uses the clock's own local time.
  if (now < NY2027_UTC_S + CELEB_S) {
    if (now < NY2027_UTC_S) { toNext = (long)(NY2027_UTC_S - now); since = celeb; }
    else { since = (long)(now - NY2027_UTC_S); year = 2027; }
  } else if (year < 2027) {                 // a zone west of Chicago, still in its 2026: 2027 was already celebrated
    toNext += 365L * 86400L;
    since = celeb;
  }
  bool readingYear = now >= NY2027_UTC_S;   // part 2 comes only after the 2027 celebration
  if (testMidS) {
    celeb = TEST_CELEB_S; flash = TEST_FLASH_S;
    if (now < testMidS) { toNext = (long)(testMidS - now); since = celeb; readingYear = false; }
    else { since = (long)(now - testMidS); year = testYear; readingYear = true; }
  } else if (kickoffTestS) { since = celeb; readingYear = true; }   // k N: straight to the reading countdown
  if (since < celeb) { c.ph = 1; c.year = year; c.flash = since < flash; c.left = celeb - since; c.a = year / 100; c.b = year % 100; }
  else if (pending && readingYear) { c.ph = 2; c.left = (long)(kick - now); cdFace(c.left, c.a, c.b); }
  else { c.ph = 0; c.left = toNext; cdFace(c.left, c.a, c.b); }
  return c;
}

// What the two numbers are, for the page
const char *cdUnit(const Cd &c) {
  if (c.kick) return "minutes : seconds";
  if (c.ph == 1) return "Happy New Year";
  return c.left >= 100L * 86400 ? "days" : c.left >= 86400 ? "days : hours" : c.left >= 3600 ? "hours : minutes" : "minutes : seconds";
}

// Brightness. Night: Clock mode, night dimming on, the time known, and the local hour inside the night hours.
bool isNight() {
  if (cfg.mode != 0 || !cfg.nightAuto || !timeOk || cfg.nightFrom == cfg.nightTo) return false;
  time_t local = (time_t)(nowS() + activeOffset());
  int h = (int)(((local % 86400) + 86400) % 86400) / 3600;
  return cfg.nightFrom < cfg.nightTo ? (h >= cfg.nightFrom && h < cfg.nightTo) : (h >= cfg.nightFrom || h < cfg.nightTo);
}
int activeLevel() { return isNight() ? cfg.dimNight : cfg.dimDay; }
int levelToScale(int pct) { int v = pct * 255 / 100; return v < 1 ? 1 : v; }

const char *modeName(int m) { return m == 2 ? "countdown" : m == 1 ? "stopwatch" : "clock"; }

void setMode(int m, const char *who);       // defined with the page handlers

// ---------- joined: control page ----------
String button(const char *action, const char *field, const String &value, const String &label, bool on = false) {
  return String("<form method=post action=") + action + " style='flex:1'><input type=hidden name=" + field +
         " value=\"" + value + "\"><button" + (on ? " class=on" : "") + ">" + label + "</button></form>";
}

// One stopwatch control. Greyed out when it would do nothing; ask is a question to confirm first, "" for none.
String swButton(const char *act, const char *label, bool enabled, const char *ask) {
  return String("<form method=post action=/sw style='flex:1'") +
         (ask[0] ? String(" onsubmit=\"return confirm('") + ask + "')\"" : String("")) + "><input type=hidden name=a value=" + act +
         "><button" + (enabled ? "" : " disabled") + ">" + label + "</button></form>";
}

String offsetLabel(int32_t offS) {
  char b[16];
  int m = abs(offS) / 60;
  snprintf(b, sizeof(b), "UTC%c%02d:%02d", offS < 0 ? '-' : '+', m / 60, m % 60);
  return b;
}

// every UTC offset in use, minutes
const int16_t OFFSETS_MIN[] = {-720, -660, -600, -570, -540, -480, -420, -360, -300, -240, -210, -180, -120, -60, 0,
                               60, 120, 180, 210, 240, 270, 300, 330, 345, 360, 390, 420, 480, 525, 540, 570, 600,
                               630, 660, 720, 765, 780, 840};

// What the display shows, for the page's script: m mode, t seconds (of the day in clock mode, elapsed in
// stopwatch mode, left in countdown mode), ok 0 while there is no time to show, run 1 while the stopwatch
// runs, r the reader number; in countdown mode u is the part (see cdNow) and y the year a celebration shows.
String stateJson() {
  uint32_t el = 0;
  bool ok = cfg.mode == 1 ? swElapsed(el) : timeOk;
  long t = el;
  int u = 0, y = 0;
  if (cfg.mode == 2 && timeOk) {
    Cd c = cdNow();
    t = c.kick ? 0 : c.left;
    u = c.ph;
    y = c.year;
  }
  if (cfg.mode == 0 && timeOk) {
    time_t local = (time_t)(nowS() + activeOffset());
    t = (long)(((local % 86400) + 86400) % 86400);
  }
  return "{\"m\":" + String(cfg.mode) + ",\"t\":" + String(t) + ",\"ok\":" + String(ok ? 1 : 0) +
         ",\"run\":" + String(cfg.swRunning ? 1 : 0) + ",\"r\":" + String(cfg.reader) + ",\"h\":" + String(cfg.hour12) +
         ",\"u\":" + String(u) + ",\"y\":" + String(y) + "}";
}

void handleState() {
  server.sendHeader("Cache-Control", "no-store");
  server.send(200, "application/json", stateJson());
}

// The display as it is now, for the picture of it on the page: 6 hex digits (rrggbb, full brightness) for
// each of the DW x DH pixels, row by row from the top left. The colors come from pixelColor(), so the page
// shows the same digits, weather, QR codes, scrolling and color pattern as the LEDs.
void handlePx() {
  static char out[DW * DH * 6 + 1];
  static const char HEX_DIGIT[] = "0123456789abcdef";
  bgTick();
  char *q = out;
  for (int y = 0; y < DH; y++)
    for (int x = 0; x < DW; x++) {
      int c[3];
      pixelColor(x, y, c[0], c[1], c[2]);
      for (int k = 0; k < 3; k++) { *q++ = HEX_DIGIT[(c[k] >> 4) & 15]; *q++ = HEX_DIGIT[c[k] & 15]; }
    }
  *q = 0;
  server.sendHeader("Cache-Control", "no-store");
  server.send(200, "text/plain", out);
}

void handleReaderPage() {
  String s = PAGE_HEAD;
  s += "<style>.on{background:#2a6;color:#fff}h3{margin:1.2em 0 .2em}button:disabled{opacity:.35}</style>";
  if (offline && !timeOk)
    s += String("<form method=post action=/offline style='background:#fe9;padding:.5em;border-radius:.4em' onsubmit=\"") + DEV_FILL + "\">" +
         DEV_FIELDS + "Running without WiFi, and the clock has no time yet. <button>Set the time from this device</button> "
         "<a href=/wifi>WiFi setup</a></form>";
  else if (offline)
    s += "<p style='background:#fe9;padding:.5em;border-radius:.4em'>Running without WiFi. The time came from a phone or computer: "
         "it drifts a little and is lost when the power goes off. \"Set from this device\" under Time zone sets it again. "
         "<a href=/wifi>WiFi setup</a></p>";
  // what the display shows now
  uint32_t el = 0;
  bool elOk = swElapsed(el);
  char now[24] = "--:--";
  if (cfg.mode == 1 && elOk) {                 // MM:SS for the first hour, then HH:MM, as on the display
    if (el < 3600) snprintf(now, sizeof(now), "%02lu:%02lu", (unsigned long)(el / 60), (unsigned long)(el % 60));
    else snprintf(now, sizeof(now), "%02lu:%02lu", (unsigned long)(el / 3600), (unsigned long)(el / 60 % 60));
  }
  if (cfg.mode == 0 && timeOk) {
    time_t local = (time_t)(nowS() + activeOffset());
    int sod = (int)(((local % 86400) + 86400) % 86400);
    if (cfg.hour12) snprintf(now, sizeof(now), "%d:%02d %s", (sod / 3600 + 11) % 12 + 1, sod / 60 % 60, sod >= 43200 ? "PM" : "AM");
    else snprintf(now, sizeof(now), "%02d:%02d", sod / 3600, sod / 60 % 60);
  }
  Cd cd = {};
  if (cfg.mode == 2 && timeOk) {
    cd = cdNow();
    snprintf(now, sizeof(now), "%02d:%02d", cd.a, cd.b);
  }
  s += String("<h3>") + (cfg.mode == 2 ? "Countdown" : cfg.mode == 1 ? "Stopwatch" : "Clock") +
       "</h3><canvas id=px width=500 height=250 style='width:100%;background:#e4e4e4;border-radius:.5em'></canvas>"
       "<div id=now style='display:none'>" + now + "</div>";
  // The picture of the display (Justin, 2026-12-06: "the app should look like the real clock"): the two
  // 24 x 24 panels with the gap between them, one dot per LED, redrawn from /px while the page is in front.
  // The clock's face is white, so off LEDs are white dots on a light grey ground (Justin, 2026-12-06; grey
  // dots on white were tried the same day and dropped). The next /px is asked for 10 ms after the last one is drawn, as fast as the clock answers, so the odometer
  // scroll shows; at 200 ms it showed two frames of a 450 ms scroll and looked slow on the phone.
  // The time in words is still kept, hidden, in #now.
  s += "<script>(function(){var c=document.getElementById('px'),g=c.getContext('2d');"
       "function draw(t){g.clearRect(0,0,500,250);for(var y=0;y<24;y++)for(var x=0;x<48;x++){"
       "var h=t.substr((y*48+x)*6,6),on=h!='000000';g.fillStyle=on?'#'+h:'#fff';g.beginPath();"
       "g.arc(10+x*10+(x>23?10:0),10+y*10,4.2,0,7);g.fill()}}"
       "function poll(){if(document.hidden){setTimeout(poll,500);return}"
       "fetch('/px').then(function(r){return r.text()}).then(function(t){"
       "if(t.length==6912)draw(t);setTimeout(poll,10)}).catch(function(){setTimeout(poll,2000)})}"
       "poll()})();</script>";
  // countdown: the same two numbers as the display (cdFace), and under them what they are, since the same
  // digits mean days:hours, hours:minutes or minutes:seconds depending on how much time is left
  if (cfg.mode == 2)
    s += String("<p id=unit style='margin:0;color:#666'>") +
         (timeOk ? cdUnit(cd) : "") + "</p>";
  if (cfg.mode == 2)
    s += "<p>The New Year countdown, every year: the time left until the next Jan 1 at midnight, " +
         (nowS() < NY2027_UTC_S ? String("Chicago time (UTC-06:00) for 2027") : offsetLabel(activeOffset())) +
         ", as days:hours, then hours:minutes in the last day, minutes:seconds in the last hour. From midnight to 12:30 AM "
         "it shows the new year, flashing for the first minute, then it starts over for the year after." +
         (!cfg.kickDone && nowS() < KICKOFF_UTC_S + KICKOFF_LATE_S ?
            " In 2027, after the celebration it counts down to the reading at 1:00 AM Chicago time, and at zero the "
            "stopwatch starts from 00:00 as the reading timer." : "") + "</p>";
  // keep the time on the page moving: count in the browser, and ask the clock for its state every 5 s
  s += "<script>var S=" + stateJson() + ",T0=Date.now();"
       "function p2(n){return(n<10?'0':'')+n}"
       "function tick(){var e=document.getElementById('now');if(!S.ok){e.textContent='--:--';return}"
       "var d=Math.floor((Date.now()-T0)/1000),t=S.m==2?Math.max(S.t-d,0):S.t+((S.m==0||S.run)?d:0);"
       "if(S.m==2&&t==0&&!S.z){S.z=1;setTimeout(sync,1500)}"
       "var q=S.m==2&&S.u==1?-1:t;"
       "if(q<0)e.textContent=p2(Math.floor(S.y/100))+':'+p2(S.y%100);else if(S.m==0){t=t%86400;var H=Math.floor(t/3600),M=p2(Math.floor(t/60)%60);"
       "e.textContent=S.h?((H+11)%12+1)+':'+M+(H>=12?' PM':' AM'):p2(H)+':'+M}"
       "else if(S.m==2&&q>=8640000)e.textContent=p2(Math.floor(q/8640000))+p2(Math.floor(q/86400)%100);"
       "else if(S.m==2&&q>=86400)e.textContent=p2(Math.floor(q/86400))+':'+p2(Math.floor(q/3600)%24);"
       "else if(q<3600)e.textContent=p2(Math.floor(q/60))+':'+p2(q%60);"
       "else e.textContent=p2(Math.floor(q/3600))+':'+p2(Math.floor(q/60)%60);"
       "var u=document.getElementById('unit');"
       "if(u&&S.m==2)u.textContent=q<0?'Happy New Year':q>=8640000?'days':q>=86400?'days : hours':q>=3600?'hours : minutes':'minutes : seconds';"
       "document.getElementById('rd').textContent=S.r}"
       "function sync(){fetch('/state').then(function(r){return r.json()}).then(function(j){"
       "if(j.m!=S.m||j.run!=S.run||j.h!=S.h){location.reload();return}S=j;T0=Date.now();tick()}).catch(function(){})}"
       "setInterval(tick,250);setInterval(sync,5000);</script>";
  // stopwatch: its state in words, then all four controls; one that would do nothing now is greyed out.
  // Shown only in Stopwatch mode, right under the big time at the top of the page (Justin, 2026-12-05;
  // he could not find it where it was, under Digit colors).
  bool swZero = !cfg.swRunning && cfg.swAccumS == 0;
  char swNow[48] = "waiting for the network time";
  if (elOk) snprintf(swNow, sizeof(swNow), "%lu:%02lu:%02lu", (unsigned long)(el / 3600), (unsigned long)(el / 60 % 60), (unsigned long)(el % 60));
  String sw = String("<p>") + (cfg.swRunning ? "Running" : swZero ? "At zero" : cfg.swStopped ? "Stopped" : "Paused") +
       (swZero ? "" : String(", ") + swNow + (cfg.swRunning ? " when this page loaded" : "")) + "</p><div class=row>" +
       swButton("start", "Start", !cfg.swRunning, cfg.swStopped && cfg.swAccumS ? "Start again from 00:00? The stopped time is cleared." : "") +
       swButton("pause", "Pause", cfg.swRunning, "") + "</div><div class=row>" +
       swButton("stop", "Stop", cfg.swRunning || (!swZero && !cfg.swStopped), cfg.swRunning ? "Stop the stopwatch? The next Start begins at 00:00." : "") +
       swButton("reset", "Reset", !swZero, "Reset the stopwatch to 00:00?") + "</div>"
       "<p>Pause holds the time, Start carries on. Stop ends the run: the next Start begins at 00:00. Reset clears it.</p>";
  if (cfg.mode == 1) s += sw;
  s += "<h3>Reader</h3><div class=n id=rd>" + String(cfg.reader) + "</div><div class=row>" +
       button("/step", "d", "-1", "&minus;") + button("/step", "d", "1", "+") + "</div>"
       "<form method=post action=/set><input name=n type=number min=0 max=" + String(READER_MAX) +
       " placeholder='Go to number'><button>Set</button></form>";
  s += "<h3>Mode</h3><div class=row>" + button("/mode", "m", "0", "Clock", cfg.mode == 0) +
       button("/mode", "m", "1", "Stopwatch", cfg.mode == 1) + button("/mode", "m", "2", "Countdown", cfg.mode == 2) + "</div>";
  s += "<h3>Digit change</h3><div class=row>";
  for (int k = 0; k < N_TRANS; k++) s += button("/trans", "t", String(k), TRANS_NAME[k], cfg.trans == k);
  s += "</div>";
  s += String("<h3>Clock hours</h3><div class=row>") + button("/hours", "h", "24", "24 hour", cfg.hour12 == 0) +
       button("/hours", "h", "12", "12 hour, AM/PM", cfg.hour12 == 1) + "</div>";
  s += String("<h3>With no WiFi at power-up</h3><div class=row>") +
       button("/net", "n", "any", "Run without WiFi after 2 minutes", cfg.wifiOnly == 0) +
       button("/net", "n", "wifi", "WiFi only", cfg.wifiOnly == 1) + "</div>";
  // a list that sends itself when changed (Justin asked for a dropdown in place of buttons, 2026-12-05)
  s += "<h3>Digit font</h3><form method=post action=/font>"
       "<select name=f onchange='this.form.submit()' style='font-size:1.4em;width:100%;padding:.4em'>";
  for (int k = 0; k < N_FONT; k++)
    s += String("<option value=") + k + (cfg.font == k ? " selected>" : ">") + FONT_NAME[k] + (k == 0 ? " (default)" : "") + "</option>";
  s += "</select></form>";
  s += "<h3>Digit colors</h3>";
  for (int k = 1; k < N_BG; k++)              // 0, Amber, is not offered
    s += String(k % 3 == 1 ? "<div class=row>" : "") + button("/bg", "p", String(k), BG_NAME[k], cfg.bg == k) +
         (k % 3 == 0 || k == N_BG - 1 ? "</div>" : "");
  // The Solid color: a field of every hue (across) from white (top) to the full color (bottom), drawn on the
  // page. A tap or drag on it sends the color under the finger at once, in the background, and the digits
  // switch to Solid (Justin, 2026-12-05: no separate "set" step as in the browser's own picker). Brightness
  // is the Brightness setting's job, so the field has no dark colors. While a finger drags, colors go out
  // with live=1 and are not written to flash; the one it lifts on is saved.
  // Shown only while the digits are on Solid (Justin, 2026-12-05); tapping Solid brings it back.
  if (cfg.bg == BG_SOLID) {
    char hex[8];
    snprintf(hex, sizeof(hex), "#%02x%02x%02x", cfg.solR, cfg.solG, cfg.solB);
    s += String("<p>Solid color: <span id=sw style='display:inline-block;width:2.2em;height:1.2em;vertical-align:middle;"
                "border:1px solid #888;background:") + hex + "'></span> <span id=hx>" + hex + "</span> "
         "<span id=cerr style='color:#c00'></span></p>"
         "<canvas id=cp width=360 height=140 style='width:100%;height:9em;touch-action:none;border-radius:.4em;cursor:crosshair'></canvas>";
    s += R"JS(<script>(function(){
var c=document.getElementById('cp'),g=c.getContext('2d'),busy=false,next=null,down=false;
for(var x=0;x<c.width;x++){var q=g.createLinearGradient(0,0,0,c.height);q.addColorStop(0,'#fff');
q.addColorStop(1,'hsl('+(x*360/c.width)+',100%,50%)');g.fillStyle=q;g.fillRect(x,0,1,c.height);}
function col(e){var r=c.getBoundingClientRect(),h=Math.min(Math.max((e.clientX-r.left)/r.width,0),0.9999)*6,
s=Math.min(Math.max((e.clientY-r.top)/r.height,0),1),i=Math.floor(h),f=h-i,
v=[[1,f,0],[1-f,1,0],[0,1,f],[0,1-f,1],[f,0,1],[1,0,1-f]][i],o='#';
for(var k=0;k<3;k++){var n=Math.round(255*(1-s+s*v[k]));o+=(n<16?'0':'')+n.toString(16);}return o;}
function send(hex,live){if(busy){next=[hex,live];return;}busy=true;
document.getElementById('sw').style.background=hex;document.getElementById('hx').textContent=hex;
var x=new XMLHttpRequest();x.open('POST','/color');x.setRequestHeader('Content-Type','application/x-www-form-urlencoded');
x.onloadend=function(){busy=false;var er=document.getElementById('cerr');
if(x.status==200){er.textContent='';document.querySelectorAll("form[action='/bg'] button").forEach(function(b){b.className=b.textContent=='Solid'?'on':'';});}
else er.textContent=x.status?x.responseText:'ERROR: the clock did not answer';
if(next){var n=next;next=null;send(n[0],n[1]);}};
x.send('x=1&c='+encodeURIComponent(hex)+(live?'&live=1':''));}
c.addEventListener('pointerdown',function(e){down=true;c.setPointerCapture(e.pointerId);send(col(e),true);});
c.addEventListener('pointermove',function(e){if(down)send(col(e),true);});
c.addEventListener('pointerup',function(e){if(down){down=false;send(col(e),false);}});
c.addEventListener('pointercancel',function(){down=false;});
})();</script>)JS";
  }
  // brightness: sliders and hour lists that send themselves when changed
  s += "<h3>Brightness</h3><p>Now: " + String(activeLevel()) + "% (" + (isNight() ? "night" : "day") + " level)</p>"
       "<form method=post action=/dim>"
       "<p>Day level: <b>" + String(cfg.dimDay) + "%</b><input type=range name=day min=1 max=100 value=" + String(cfg.dimDay) +
       " oninput=\"this.previousElementSibling.textContent=this.value+'%'\" onchange='this.form.submit()' style='padding:0'></p>"
       "<p>Night level: <b>" + String(cfg.dimNight) + "%</b><input type=range name=night min=1 max=100 value=" + String(cfg.dimNight) +
       " oninput=\"this.previousElementSibling.textContent=this.value+'%'\" onchange='this.form.submit()' style='padding:0'></p>"
       "<p>Night hours: from <select name=from onchange='this.form.submit()' style='font-size:1.2em'>";
  for (int h = 0; h < 24; h++) s += String("<option value=") + h + (h == cfg.nightFrom ? " selected>" : ">") + (h < 10 ? "0" : "") + h + ":00</option>";
  s += "</select> to <select name=to onchange='this.form.submit()' style='font-size:1.2em'>";
  for (int h = 0; h < 24; h++) s += String("<option value=") + h + (h == cfg.nightTo ? " selected>" : ">") + (h < 10 ? "0" : "") + h + ":00</option>";
  s += "</select></p></form><p>Night dimming (Clock mode only):</p><div class=row>" +
       button("/dim", "auto", "1", "On", cfg.nightAuto == 1) + button("/dim", "auto", "0", "Off", cfg.nightAuto == 0) + "</div>";
  // weather block shown in Clock mode
  {
    String now = "off";
    if (cfg.wxOn) {
      if (!wxHavePlace()) now = "no place yet (waiting for the WyoLum reply)";
      else if (!wxOk) now = cfg.mode == 0 ? "no reading yet" : "no reading yet (fetched in Clock mode only)";
      else now = String(wxTempShown()) + "&deg;" + (cfg.wxUnitC ? "C" : "F") + (wxIcon >= 0 ? String(", ") + WX_NAME[wxIcon] : String("")) +
                 ", read " + String((long)((nowS() - wxAtS) / 60)) + " min ago" + (wxFresh() ? "" : " (too old, not shown)");
    }
    String place = !wxHavePlace() ? String("not known yet") : String(wxLat(), 2) + ", " + String(wxLon(), 2);
    if (!cfg.wxManual && locOk && locPlace[0]) place = htmlEscape(locPlace) + " (" + place + ")";
    s += "<h3>Weather (Clock mode)</h3><p>Now: " + now + "</p><div class=row>" +
         button("/wx", "on", "1", "On", cfg.wxOn == 1) + button("/wx", "on", "0", "Off", cfg.wxOn == 0) + "</div><div class=row>" +
         button("/wx", "unit", "f", "&deg;F", cfg.wxUnitC == 0) + button("/wx", "unit", "c", "&deg;C", cfg.wxUnitC == 1) + "</div>"
         "<p>Place: " + place + (cfg.wxManual ? " (set by hand)" : " (from the internet address, so the city can be wrong)") + "</p><div class=row>" +
         button("/wx", "loc", "auto", "Auto place", cfg.wxManual == 0) + "</div>"
         "<form method=post action=/wx><p>Latitude <input name=lat size=7 value=\"" + (wxHavePlace() ? String(wxLat(), 2) : String("")) +
         "\" style='font-size:1.1em;width:5em'> Longitude <input name=lon size=8 value=\"" + (wxHavePlace() ? String(wxLon(), 2) : String("")) +
         "\" style='font-size:1.1em;width:5em'></p><button>Set place by hand</button></form>";
  }
  s += "<h3>Time zone</h3><p>Now: " + offsetLabel(activeOffset()) + (offline ? " (from a device, no network)" : cfg.tzAuto ? " (auto)" : " (manual)") + "</p><div class=row>" +
       button("/tz", "auto", "1", "Auto: " + offsetLabel(cfg.offsetS), cfg.tzAuto) + "</div>"
       "<form method=post action=/tz><select name=off style='font-size:1.4em;width:100%;padding:.4em'>";
  for (unsigned k = 0; k < sizeof(OFFSETS_MIN) / sizeof(OFFSETS_MIN[0]); k++) {
    int32_t offS = OFFSETS_MIN[k] * 60;
    s += "<option value=" + String(OFFSETS_MIN[k]) + (offS == activeOffset() ? " selected>" : ">") + offsetLabel(offS) + "</option>";
  }
  s += "</select><button>Use this offset</button></form>";
  // Justin, 2026-12-07: a way to set the zone (and the time, if there is none) without WyoLum. The browser
  // sends its own UTC offset and time; see handleZone().
  s += "<form method=post action=/tz onsubmit=\"this.off.value=-new Date().getTimezoneOffset();"
       "this.epoch.value=Math.round(Date.now()/1000)\"><input type=hidden name=dev value=1><input type=hidden name=off>"
       "<input type=hidden name=epoch><button>Set from this device</button></form>"
       "<p style='color:#888;font-size:.9em'>Takes this phone or computer's UTC offset as the manual offset (it will not follow "
       "daylight saving by itself; press again after a change). Sets the time too, but only while the clock has no network time.</p>";
  // map: a tap picks the whole-hour offset of that 15 degree longitude band (-12 to +12), not the legal zone
  s += "<p>Or tap the map (picks by longitude, no daylight saving):</p>"
       "<svg id=map viewBox='0 0 360 180' style='width:100%;background:#cde;border-radius:.4em;touch-action:manipulation'>"
       "<path fill=#789 d='";
  s += WORLD_PATH;
  s += "'/>";
  for (int x = 0; x < 24; x++) s += "<path stroke=#fff stroke-width=.3 opacity=.6 d='M" + String(7.5f + 15 * x, 1) + " 0v180'/>";
  s += "<rect y=0 height=180 width=15 fill=#2a6 opacity=.45 x=" + String(172.5f + activeOffset() / 240.0f, 2) + "></rect></svg>"
       "<form id=mapf method=post action=/tz><input type=hidden name=off id=mapo></form>"
       "<script>document.getElementById('map').onclick=function(e){var r=this.getBoundingClientRect();"
       "var h=Math.round(((e.clientX-r.left)/r.width*360-180)/15);h=Math.max(-12,Math.min(12,h));"
       "document.getElementById('mapo').value=h*60;document.getElementById('mapf').submit();};</script>"
       "<p><a href=/>Refresh</a></p><p style='color:#888;font-size:.8em'>Firmware built " BUILD_STAMP "</p>"
       // every control reloads the page; this puts it back where it was scrolled to (Justin, 2026-12-05)
       "<script>try{scrollTo(0,+sessionStorage.getItem('y')||0);"
       "addEventListener('scroll',function(){sessionStorage.setItem('y',scrollY)})}catch(e){}</script></body></html>";
  server.sendHeader("Cache-Control", "no-store");   // always a fresh page, never a browser's saved copy
  server.send(200, "text/html", s);
}

void setReader(long n, const char *who) {
  if (n < 0 || n > READER_MAX) {
    Serial.printf("ERROR: %s asked for reader %ld, outside 0 to %d; unchanged at %ld\n", who, n, READER_MAX, (long)cfg.reader);
    return;
  }
  cfg.reader = n;
  saveConfig();
  lastPrint = 0;                            // redraw at once
  Serial.printf("reader %ld (%s)\n", (long)cfg.reader, who);
}

void redirectHome() {
  server.sendHeader("Cache-Control", "no-store");
  server.sendHeader("Location", "/");
  server.send(303, "text/plain", "");
}

void handleStep() {
  setReader(cfg.reader + server.arg("d").toInt(), "page +/-");
  redirectHome();
}

void handleBg() {
  String v = server.arg("p");
  int n = v.toInt();
  if (v.length() != 1 || v[0] < '1' || n >= N_BG) {
    server.send(400, "text/plain", "ERROR: pattern must be a number from 1 to " + String(N_BG - 1));
    return;
  }
  cfg.bg = n;
  saveConfig();
  lastPrint = 0;
  Serial.printf("background pattern %d %s\n", n, BG_NAME[n]);
  redirectHome();
}

// c = "#rrggbb" from the page's color field. Makes it the Solid color and switches the digits to Solid.
void handleColor() {
  String v = server.arg("c");
  bool ok = v.length() == 7 && v[0] == '#';
  for (int k = 1; ok && k < 7; k++) ok = isxdigit((unsigned char)v[k]);
  long n = ok ? strtol(v.c_str() + 1, nullptr, 16) : 0;
  if (!ok || n == 0) {
    server.send(400, "text/plain", ok ? "ERROR: black would turn the digits off; pick another color"
                                      : "ERROR: color must look like #rrggbb, got '" + v + "'");
    return;
  }
  cfg.solR = solR = (n >> 16) & 255;
  cfg.solG = solG = (n >> 8) & 255;
  cfg.solB = solB = n & 255;
  cfg.solMagic = SOL_MAGIC;
  cfg.bg = BG_SOLID;
  bool live = server.hasArg("live");          // a color passed over while dragging: shown, not written to flash
  if (!live) saveConfig();
  lastPrint = 0;
  if (!live) Serial.printf("solid digit color #%06lx, digit colors set to Solid\n", n);
  if (server.hasArg("x")) server.send(200, "text/plain", "ok");   // sent by the page's script: no page reload
  else redirectHome();
}

void setMode(int m, const char *who) {
  if (m < 0 || m > 2) {
    Serial.printf("ERROR: %s asked for mode %d; modes are 0 clock, 1 stopwatch, 2 countdown; unchanged at %s\n",
                  who, m, modeName(cfg.mode));
    return;
  }
  cfg.mode = m;
  saveConfig();
  lastPrint = 0;
  Serial.printf("mode %s (%s)\n", modeName(cfg.mode), who);
}

void handleFont() {
  String v = server.arg("f");
  int n = v.toInt();
  if (v.length() != 1 || !isDigit(v[0]) || n >= N_FONT) {
    server.send(400, "text/plain", "ERROR: font must be a number from 0 to " + String(N_FONT - 1));
    return;
  }
  cfg.font = n;
  saveConfig();
  lastPrint = 0;
  Serial.printf("digit font %d %s\n", n, FONT_NAME[n]);
  redirectHome();
}

void handleTrans() {
  String v = server.arg("t");
  int n = v.toInt();
  if (v.length() != 1 || !isDigit(v[0]) || n >= N_TRANS) {
    server.send(400, "text/plain", "ERROR: t must be a number from 0 to " + String(N_TRANS - 1) + "; nothing changed");
    return;
  }
  cfg.trans = transMode = n;
  saveConfig();
  lastPrint = 0;
  Serial.printf("digit transition %d %s\n", n, TRANS_NAME[n]);
  redirectHome();
}

void handleHours() {
  String v = server.arg("h");
  if (v != "12" && v != "24") {
    server.send(400, "text/plain", "ERROR: h must be 12 or 24; nothing changed");
    return;
  }
  cfg.hour12 = v == "12";
  saveConfig();
  lastPrint = 0;
  Serial.printf("clock hours: %s\n", cfg.hour12 ? "12 hour, AM/PM" : "24 hour");
  redirectHome();
}

// What the clock does at power-up when it finds no WiFi and nobody joins its access point: saved in flash
void handleNet() {
  String v = server.arg("n");
  if (v != "wifi" && v != "any") {
    server.send(400, "text/plain", "ERROR: n must be wifi or any; nothing changed");
    return;
  }
  cfg.wifiOnly = v == "wifi";
  saveConfig();
  Serial.printf("with no WiFi at power-up: %s\n", cfg.wifiOnly ? "WiFi only, the setup codes stay" : "runs without WiFi after the wait");
  redirectHome();
}

void handleMode() {
  String m = server.arg("m");
  if (m != "0" && m != "1" && m != "2") {
    server.send(400, "text/plain", "ERROR: mode must be 0 (clock), 1 (stopwatch) or 2 (countdown)");
    return;
  }
  setMode(m.toInt(), "page");
  redirectHome();
}

void handleStopwatch() {
  String a = server.arg("a");
  if (a == "start") {
    cfg.mode = 1;                             // Start also puts the stopwatch on the display (Justin, 2026-12-05)
    if (!cfg.swRunning) {
      if (cfg.swStopped) cfg.swAccumS = 0;    // after Stop a new run begins at zero; after Pause it carries on
      cfg.swStopped = 0;
      cfg.swEpochBasis = timeOk;
      cfg.swStartS = timeOk ? (uint32_t)nowS() : upS();
      cfg.swRunning = 1;
    }
  } else if (a == "pause" || a == "stop") {
    if (cfg.swRunning) {
      uint32_t el;
      if (!swElapsed(el)) {
        server.send(409, "text/plain", "ERROR: cannot " + a + " before the network time is back; try again shortly");
        return;
      }
      cfg.swAccumS = el;
      cfg.swRunning = 0;
      cfg.swStopped = 0;
    }
    if (a == "stop") cfg.swStopped = cfg.swAccumS ? 1 : 0;   // also turns a pause into a stop
  } else if (a == "reset") {
    cfg.swAccumS = 0;
    cfg.swRunning = 0;
    cfg.swStopped = 0;
  } else {
    server.send(400, "text/plain", "ERROR: stopwatch action must be start, pause, stop or reset");
    return;
  }
  saveConfig();
  lastPrint = 0;
  Serial.printf("stopwatch %s: now %s, %lu s counted before this run\n", a.c_str(),
                cfg.swRunning ? "running" : cfg.swStopped ? "stopped" : cfg.swAccumS ? "paused" : "at zero", (unsigned long)cfg.swAccumS);
  redirectHome();
}

// Brightness settings: any of day, night (1 to 100), from, to (0 to 23), auto (0 or 1). Nothing is changed
// unless every value sent is good.
void handleDim() {
  struct { const char *name; int lo, hi; uint8_t *dst; } f[] = {
    {"day", 1, 100, &cfg.dimDay}, {"night", 1, 100, &cfg.dimNight}, {"from", 0, 23, &cfg.nightFrom},
    {"to", 0, 23, &cfg.nightTo}, {"auto", 0, 1, &cfg.nightAuto}};
  int val[5], n = 0;
  for (int k = 0; k < 5; k++) {
    val[k] = -1;
    if (!server.hasArg(f[k].name)) continue;
    String v = server.arg(f[k].name);
    bool digits = v.length() > 0 && v.length() <= 3;
    for (unsigned i = 0; digits && i < v.length(); i++) digits = isDigit(v[i]);
    if (!digits || v.toInt() < f[k].lo || v.toInt() > f[k].hi) {
      server.send(400, "text/plain", String("ERROR: ") + f[k].name + " must be a number from " + f[k].lo + " to " + f[k].hi + "; nothing changed");
      return;
    }
    val[k] = v.toInt();
    n++;
  }
  if (n == 0) { server.send(400, "text/plain", "ERROR: send day, night, from, to or auto; nothing changed"); return; }
  for (int k = 0; k < 5; k++) if (val[k] >= 0) *f[k].dst = val[k];
  saveConfig();
  lastPrint = 0;
  Serial.printf("brightness settings: day %d%%, night %d%%, night %02d:00 to %02d:00, night dimming %s\n", cfg.dimDay, cfg.dimNight,
                cfg.nightFrom, cfg.nightTo, cfg.nightAuto ? "on" : "off");
  redirectHome();
}

// on=0|1, unit=f|c, loc=auto, or lat and lon (degrees, north and east positive) together
void handleWx() {
  String on = server.arg("on"), unit = server.arg("unit"), loc = server.arg("loc");
  bool place = false;
  if (server.hasArg("on")) {
    if (on != "0" && on != "1") { server.send(400, "text/plain", "ERROR: on must be 0 or 1; nothing changed"); return; }
    cfg.wxOn = on == "1";
  } else if (server.hasArg("unit")) {
    if (unit != "f" && unit != "c") { server.send(400, "text/plain", "ERROR: unit must be f or c; nothing changed"); return; }
    cfg.wxUnitC = unit == "c";
  } else if (server.hasArg("loc")) {
    if (loc != "auto") { server.send(400, "text/plain", "ERROR: loc must be auto; nothing changed"); return; }
    place = cfg.wxManual != 0;
    cfg.wxManual = 0;
  } else if (server.hasArg("lat") || server.hasArg("lon")) {
    String la = server.arg("lat"), lo = server.arg("lon");
    la.trim();
    lo.trim();
    float lat, lon;
    if (!parseNumber(la, 90, lat) || !parseNumber(lo, 180, lon)) {
      server.send(400, "text/plain", "ERROR: latitude must be a number from -90 to 90 and longitude from -180 to 180 (north and east positive, "
                                     "so Chicago is 41.88 and -87.63); nothing changed");
      return;
    }
    cfg.wxManual = 1;
    cfg.wxLat100 = (int16_t)lroundf(lat * 100);
    cfg.wxLon100 = (int16_t)lroundf(lon * 100);
    place = true;
  } else {
    server.send(400, "text/plain", "ERROR: send on, unit, loc, or lat and lon; nothing changed");
    return;
  }
  if (place) { wxOk = false; }                // the old reading was for another place
  if (place || server.hasArg("on")) wxNextS = 0;   // fetch at the next pass of loop()
  saveConfig();
  lastPrint = 0;
  Serial.printf("weather settings: %s, %s, place %s", cfg.wxOn ? "on" : "off", cfg.wxUnitC ? "C" : "F", cfg.wxManual ? "by hand" : "auto");
  if (wxHavePlace()) Serial.printf(" (%.2f, %.2f)", wxLat(), wxLon());
  Serial.println();
  redirectHome();
}

void handleZone() {
  if (offline) {                              // no network: nothing is saved, the offset lives in offlineOffS
    if (server.arg("dev") == "1") {
      long m;
      unsigned long long e;
      if (!deviceTime(m, e)) return;
      setTimeFrom(e, m);
    } else if (server.arg("auto") == "1") {
      server.send(400, "text/plain", "ERROR: Auto needs a network, and the clock is running without one");
      return;
    } else {
      long m = server.arg("off").toInt();
      bool known = false;
      for (unsigned k = 0; k < sizeof(OFFSETS_MIN) / sizeof(OFFSETS_MIN[0]); k++) known = known || OFFSETS_MIN[k] == m;
      if (!known || server.arg("off").length() == 0) {
        server.send(400, "text/plain", "ERROR: that is not a UTC offset on the list");
        return;
      }
      offlineOffS = m * 60;
    }
    lastPrint = 0;
    redirectHome();
    return;
  }
  if (server.arg("auto") == "1") {
    cfg.tzAuto = 1;
  } else if (server.arg("dev") == "1") {
    // from the browser: off, its UTC offset in minutes; epoch, its time in seconds since 1970 (UTC)
    long m;
    unsigned long long e;
    if (!deviceTime(m, e)) return;
    cfg.manualOffsetS = m * 60;
    cfg.tzAuto = 0;
    if (!timeOk) {
      struct timeval tv = {(time_t)e, 0};
      settimeofday(&tv, nullptr);              // loop() sees the time and moves a running stopwatch onto it
      Serial.printf("time set from the page's device: %llu s since 1970 (there was no network time)\n", e);
    } else {
      Serial.printf("time left on the network time; the page's device is %+lld s from it\n", (long long)e - (long long)nowS());
    }
  } else {
    long m = server.arg("off").toInt();
    bool known = false;
    for (unsigned k = 0; k < sizeof(OFFSETS_MIN) / sizeof(OFFSETS_MIN[0]); k++) known = known || OFFSETS_MIN[k] == m;
    if (!known || server.arg("off").length() == 0) {
      server.send(400, "text/plain", "ERROR: that is not a UTC offset on the list");
      return;
    }
    cfg.manualOffsetS = m * 60;
    cfg.tzAuto = 0;
  }
  saveConfig();
  lastPrint = 0;
  Serial.printf("time zone %s, offset %+ld s\n", cfg.tzAuto ? "auto" : "manual", (long)activeOffset());
  redirectHome();
}

void handleSet() {
  String n = server.arg("n");
  n.trim();
  bool digits = n.length() > 0 && n.length() <= 4;
  for (unsigned i = 0; digits && i < n.length(); i++) digits = isDigit(n[i]);
  if (!digits) {
    server.send(400, "text/plain", "ERROR: the reader number must be digits only, 0 to " + String(READER_MAX));
    return;
  }
  setReader(n.toInt(), "page text box");
  redirectHome();
}

// ---------- time ----------
// "utc_offset": "-0500" in the WyoLum reply -> seconds. Returns false if absent or malformed.
bool parseOffset(const String &body, int32_t &out) {
  int k = body.indexOf("\"utc_offset\"");
  if (k < 0) return false;
  int q0 = body.indexOf('"', body.indexOf(':', k) + 1);
  int q1 = body.indexOf('"', q0 + 1);
  if (q0 < 0 || q1 != q0 + 6) return false;
  String v = body.substring(q0 + 1, q1);    // sign and four digits
  if (v[0] != '+' && v[0] != '-') return false;
  for (int i = 1; i < 5; i++) if (!isDigit(v[i])) return false;
  int hh = (v[1] - '0') * 10 + (v[2] - '0'), mm = (v[3] - '0') * 10 + (v[4] - '0');
  if (hh > 14 || mm > 59) return false;
  out = (v[0] == '-' ? -1 : 1) * (hh * 3600 + mm * 60);
  return true;
}

// Called by drawFace() in Clock mode. Icon on columns 2 to 8; the temperature and a 2 x 2 degree mark after it.
void drawWeather() {
  if (wxTestIcon < 0 && (!cfg.wxOn || !wxFresh())) return;
  int wxIcon = wxTestIcon >= 0 ? wxTestIcon : ::wxIcon;
  if (wxIcon >= 0)
    for (int y = 0; y < 5; y++)
      for (int x = 0; x < 7; x++) {
        char c = WX_ICON[wxIcon][y][x];
        if (c == '.') continue;
        fb[READER_Y + y][2 + x] = 1;
        fbFixed[READER_Y + y][2 + x] = c == 'Y' ? 1 : c == 'W' ? 2 : c == 'R' ? 3 : c == 'w' ? 5 : 4;
      }
  char buf[8];
  snprintf(buf, sizeof(buf), "%d", wxTempShown());   // -94 to 140 after the range check in fetchWeather()
  int x = drawText(buf, strlen(buf) >= 3 ? 10 : 11, READER_Y, 1);   // three characters end on the last column
  for (int a = 0; a < 2; a++) for (int b = 0; b < 2; b++) dot(x + a, READER_Y + b);
}

// "key": "text" anywhere in a JSON reply
bool jsonText(const String &body, const char *key, String &out) {
  int k = body.indexOf(String("\"") + key + "\"");
  if (k < 0) return false;
  int q0 = body.indexOf('"', body.indexOf(':', k) + 1);
  int q1 = body.indexOf('"', q0 + 1);
  if (q0 < 0 || q1 < 0) return false;
  out = body.substring(q0 + 1, q1);
  return true;
}

// A plain decimal number, nothing else in v, with |value| <= lim
bool parseNumber(const String &v, float lim, float &out) {
  if (v.length() == 0 || v.length() > 12) return false;
  int digits = 0, dots = 0;
  for (unsigned i = 0; i < v.length(); i++) {
    if (isDigit(v[i])) digits++;
    else if (v[i] == '.') dots++;
    else if (!(i == 0 && (v[i] == '-' || v[i] == '+'))) return false;
  }
  if (digits == 0 || dots > 1) return false;
  out = v.toFloat();
  return out >= -lim && out <= lim;
}

// "key":number after position from in a JSON reply
bool jsonNumber(const String &body, int from, const char *key, float lim, float &out) {
  String pat = String("\"") + key + "\":";
  int k = body.indexOf(pat, from);
  if (k < 0) return false;
  int a = k + pat.length(), b = a;
  while (b < (int)body.length() && (isDigit(body[b]) || body[b] == '-' || body[b] == '.' || body[b] == ' ')) b++;
  String v = body.substring(a, b);
  v.trim();
  return parseNumber(v, lim, out);
}

// The place in the WyoLum reply, kept in RAM for the weather. Called with every good reply.
void parsePlace(const String &body) {
  String la, lo, city, region;
  float lat, lon;
  if (!jsonText(body, "latitude", la) || !jsonText(body, "longitude", lo) || !parseNumber(la, 90, lat) || !parseNumber(lo, 180, lon)) {
    Serial.println("ERROR: no usable latitude and longitude in the WyoLum reply; the weather keeps the place it had, if any");
    return;
  }
  bool moved = !locOk || fabsf(lat - locLat) > 0.005f || fabsf(lon - locLon) > 0.005f;
  locOk = true;
  locLat = lat;
  locLon = lon;
  jsonText(body, "city", city);
  jsonText(body, "region", region);
  snprintf(locPlace, sizeof(locPlace), "%s%s%s", city.c_str(), city.length() && region.length() ? ", " : "", region.c_str());
  Serial.printf("place from the internet address: %s (%.2f, %.2f)\n", locPlace[0] ? locPlace : "no name", lat, lon);
  if (moved && !cfg.wxManual) { wxOk = false; wxNextS = 0; }   // a reading for another place is not shown
}

void fetchWeather() {
  char url[160];
  snprintf(url, sizeof(url), "https://api.open-meteo.com/v1/forecast?latitude=%.2f&longitude=%.2f&current=temperature_2m,weather_code,is_day",
           wxLat(), wxLon());
  WiFiClientSecure client;
  client.setInsecure();                     // no certificate check: the reply is only the weather
  HTTPClient http;
  http.setTimeout(12000);
  bool ok = false;
  if (!http.begin(client, url)) {
    Serial.println("ERROR: weather fetch could not start (DNS or TLS)");
  } else {
    int code = http.GET();
    if (code != 200) {
      Serial.printf("ERROR: weather fetch returned %d\n", code);
    } else {
      String body = http.getString();
      int c = body.indexOf("\"current\":");   // not "current_units":, which comes first and holds the unit names
      float t, wc, day;
      if (c < 0 || !jsonNumber(body, c, "temperature_2m", 1000, t) || !jsonNumber(body, c, "weather_code", 99, wc) ||
          !jsonNumber(body, c, "is_day", 1, day)) {
        Serial.println("ERROR: the weather reply has no usable current temperature, weather code and day flag");
      } else if (t < -70 || t > 60) {
        Serial.printf("ERROR: weather reply gives %.1f C, outside -70 to 60; not shown\n", t);
      } else {
        ok = true;
        wxOk = true;
        wxAtS = nowS();
        wxTempC10 = (int)lroundf(t * 10);
        wxIcon = wxIconOf((int)wc, day > 0.5f);
        if (wxIcon < 0) Serial.printf("ERROR: weather code %d is not in the icon table; the temperature shows without an icon\n", (int)wc);
        Serial.printf("weather %.1f C, code %d (%s), %s, for %.2f, %.2f\n", t, (int)wc, wxIcon >= 0 ? WX_NAME[wxIcon] : "no icon",
                      day > 0.5f ? "day" : "night", wxLat(), wxLon());
        lastPrint = 0;                        // redraw now
      }
    }
    http.end();
  }
  wxNextS = nowS() + (ok ? WX_REFRESH_S : WX_RETRY_S);
}

void fetchOffset() {
  WiFiClientSecure client;
  client.setInsecure();                     // no certificate check: the reply is only a time zone
  HTTPClient http;
  http.setTimeout(12000);
  http.setFollowRedirects(HTTPC_STRICT_FOLLOW_REDIRECTS);
  bool ok = false;
  if (!http.begin(client, OFFSET_URL)) {
    Serial.println("ERROR: offset fetch could not start (DNS or TLS)");
  } else {
    int code = http.GET();
    if (code != 200) {
      Serial.printf("ERROR: offset fetch returned %d\n", code);
    } else {
      int32_t off;
      String body = http.getString();
      parsePlace(body);
      if (!parseOffset(body, off)) {
        Serial.println("ERROR: no usable utc_offset in the WyoLum reply");
      } else {
        ok = true;
        offsetOk = true;
        if (off != cfg.offsetS) { cfg.offsetS = off; saveConfig(); }
        Serial.printf("UTC offset %+ld s\n", (long)off);
      }
    }
    http.end();
  }
  nextOffsetMs = millis() + (ok ? OFFSET_REFRESH_MS : OFFSET_RETRY_MS);
}

bool joinWifi() {
  Serial.printf("joining '%s'", cfg.ssid);
  WiFi.mode(WIFI_STA);
  WiFi.setHostname(HOST_NAME);
  // Not begin(): that call does not return until the join is over, several seconds in which the splash would
  // stand still.
  WiFi.beginNoBlock(cfg.ssid, cfg.pass);
  uint32_t t0 = millis(), dotMs = t0;
  joinRun = true;                           // the second core shows it once the title is over, until stopJoining()
  while (WiFi.status() != WL_CONNECTED && millis() - t0 < JOIN_MS) {
    delay(20);
    bootBlink();
    if (millis() - dotMs >= 500) { dotMs += 500; Serial.print("."); }
  }
  stopJoining();
  Serial.println();
  if (WiFi.status() != WL_CONNECTED) {
    Serial.printf("ERROR: could not join '%s' in %lu s\n", cfg.ssid, (unsigned long)(JOIN_MS / 1000));
    WiFi.disconnect(true);
    return false;
  }
  Serial.printf("joined, address %s\n", WiFi.localIP().toString().c_str());
  return true;
}

// The control page's addresses. In the access point "/" is already taken by handleSetupPage(), which hands on.
void clockRoutes() {
  server.on("/", handleReaderPage);
  server.on("/state", handleState);
  server.on("/px", handlePx);
  server.on("/step", HTTP_POST, handleStep);
  server.on("/set", HTTP_POST, handleSet);
  server.on("/mode", HTTP_POST, handleMode);
  server.on("/bg", HTTP_POST, handleBg);
  server.on("/color", HTTP_POST, handleColor);
  server.on("/sw", HTTP_POST, handleStopwatch);
  server.on("/dim", HTTP_POST, handleDim);
  server.on("/font", HTTP_POST, handleFont);
  server.on("/tz", HTTP_POST, handleZone);
  server.on("/wx", HTTP_POST, handleWx);
  server.on("/hours", HTTP_POST, handleHours);
  server.on("/net", HTTP_POST, handleNet);
  server.on("/trans", HTTP_POST, handleTrans);
}

bool weatherDue() { return cfg.wxOn && cfg.mode == 0 && timeOk && wxHavePlace() && nowS() >= wxNextS && WiFi.status() == WL_CONNECTED; }

void startClock() {
  NTP.begin("pool.ntp.org", "time.nist.gov");
  uint32_t t0 = millis();
  uint32_t qrMs = t0;
  while (!clockSet() && millis() - t0 < NTP_WAIT_MS) {
    delay(200);
    bootBlink();
    if (millis() - qrMs >= 1000) { qrMs = millis(); drawBootQr(); }
  }
  timeOk = clockSet();
  if (timeOk) swRebase();
  if (!timeOk) Serial.println("ERROR: no NTP time yet; it keeps trying in the background");
  drawBootQr();
  fetchOffset();
  drawBootQr();
  if (weatherDue()) fetchWeather();
  if (!MDNS.begin(HOST_NAME)) Serial.println("ERROR: could not start mDNS; use the numeric address");
  clockRoutes();
  server.begin();
  MDNS.addService("http", "tcp", 80);
  Serial.printf("reader page at http://%s.local or http://%s\n", HOST_NAME, WiFi.localIP().toString().c_str());
}

const uint32_t AP_ONCE_MARK = 0x41504F4E;      // "APON"
void serialCommand(String line) {
  line.trim();
  if (line.length() == 0) return;
  if (line == "a") {
    // test: restart straight into the access point, keeping the saved WiFi. The mark survives the restart in
    // a watchdog scratch register and is cleared when read. With saved WiFi the access point gives up after
    // AP_RETRY_MS with no phone joined and restarts onto the WiFi again.
    watchdog_hw->scratch[0] = AP_ONCE_MARK;
    Serial.println("restarting into the access point once; the saved WiFi is kept");
    delay(500);
    rp2040.reboot();
  } else if (line == "x") {
    cfg.ssid[0] = 0; cfg.pass[0] = 0;
    saveConfig();
    Serial.println("WiFi forgotten, restarting");
    delay(500);
    rp2040.reboot();
  } else if (line.startsWith("j ") && line.length() > 2 && isDigit(line[2])) {
    long n = line.substring(2).toInt();
    if (n > 600) {
      Serial.println("ERROR: j takes 0 to 600 seconds");
    } else {
      joinTestUntilMs = n ? millis() + n * 1000UL : 0;
      if (joinTestUntilMs == 0 && n) joinTestUntilMs = 1;
      if (n) joinRun = true;
      else stopJoining();
      lastPrint = 0;
      Serial.printf("joining text test %s\n", n ? "started" : "ended");
    }
  } else if (line.startsWith("q ") && line.length() > 2 && isDigit(line[2])) {
    long n = line.substring(2).toInt();
    if (n > 600) {
      Serial.println("ERROR: q takes 0 to 600 seconds");
    } else {
      qrTestUntilMs = n ? millis() + n * 1000UL : 0;
      if (qrTestUntilMs == 0 && n) qrTestUntilMs = 1;
      lastPrint = 0;
      Serial.printf("QR test %s\n", n ? "started" : "ended");
    }
  } else if (line.startsWith("i ")) {
    // test: i N T shows weather icon N (0 to 8) with T degrees in Clock mode; i -1 ends it
    int n = -2, t = 72;
    int got = sscanf(line.c_str() + 2, "%d %d", &n, &t);
    if (got < 1 || n < -1 || n >= N_WX_ICON || t < -99 || t > 199) {
      Serial.printf("ERROR: i takes an icon 0 to %d (or -1 to end) and a temperature -99 to 199\n", N_WX_ICON - 1);
    } else {
      wxTestIcon = n;
      wxTestTemp = t;
      lastPrint = 0;
      if (n < 0) Serial.println("weather icon test ended");
      else Serial.printf("TEST: weather icon %d (%s), %d degrees; i -1 or a restart ends it\n", n, WX_NAME[n], t);
    }
  } else if (line.startsWith("t ") && line.length() > 2 && isDigit(line[2])) {
    // test: t N Y, the countdown reads the time as N s before local midnight, Jan 1 of year Y (2028 if left out)
    long n = 0;
    int y = 2028;
    int got = sscanf(line.c_str() + 2, "%ld %d", &n, &y);
    if (got < 1 || n < 0 || n > 86400L * 300 || y < 2028 || y > 2160) Serial.println("ERROR: t takes 0 (end) to 25920000 seconds and a year 2028 to 2160");
    else if (n > 0 && !timeOk) Serial.println("ERROR: no network time yet, so the countdown cannot be shifted");
    else {
      cdShiftS = n ? yearStartS(y) - activeOffset() - n - nowS() : 0;
      lastPrint = 0;
      if (n) Serial.printf("TEST: the countdown reads the time %lld s ahead: %d comes %ld s from now, local time; t 0 or a restart ends it\n", (long long)cdShiftS, y, n);
      else Serial.println("countdown back on the real time");
    }
  } else if (line.startsWith("s ") && line.length() > 2) {
    // test: the network time from one named server, or (s 0) from the real ones again. Each use asks the
    // server at once, within about 5 s. Whatever was timed on the old date (the stopwatch, the weather's age)
    // is wrong afterwards; a restart clears all of it.
    IPAddress ip;
    String a = line.substring(2);
    if (apMode || offline) Serial.println("ERROR: s needs the clock on a WiFi network");
    else if (a == "0") {
      NTP.begin("pool.ntp.org", "time.nist.gov");
      lastPrint = 0;
      Serial.println("network time asked of the real servers again");
    } else if (!ip.fromString(a)) Serial.println("ERROR: s takes an address like 192.168.1.20, or 0 for the real servers");
    else {
      NTP.begin(ip);
      lastPrint = 0;
      Serial.printf("TEST: network time now asked of %s; s 0 or a restart goes back to the real servers\n", a.c_str());
    }
  } else if (line == "w") {
    leftPanelFirst = !leftPanelFirst;
    buildMap();
    lastPrint = 0;
    Serial.printf("first panel in the chain now shows the %s half\n", leftPanelFirst ? "hours" : "minutes and reader");
  } else if (line[0] == 'r' && line.length() > 2) {
    setReader(line.substring(1).toInt(), "serial");
  } else if (line.length() == 3 && line.startsWith("m ") && isDigit(line[2])) {
    setMode(line[2] - '0', "serial");
  } else if ((line.startsWith("y ") || line.startsWith("n ")) && line.length() > 2 && isDigit(line[2])) {
    // tests: n N, the New Year N s from now with a 20 s celebration (8 s flashing), then the real countdown
    // again; y N, the same and then the reading 40 s after that midnight (the whole event night)
    long n = line.substring(2).toInt();
    bool night = line[0] == 'y';
    if (n <= 0) Serial.println("ERROR: needs a number of seconds above 0; k 0 ends a test");
    else if (!timeOk) Serial.println("ERROR: no network time yet, so a test midnight cannot be set");
    else {
      time_t local = (time_t)(nowS() + activeOffset());
      struct tm tm;
      gmtime_r(&local, &tm);
      testYear = tm.tm_year + 1900 + 1;
      testMidS = nowS() + n;
      kickoffTestS = night ? testMidS + TEST_GAP_S : 0;
      lastPrint = 0;
      Serial.printf("TEST: %d comes %ld s from now, celebration 20 s (8 s flashing)%s\n", testYear, n,
                    night ? ", reading 40 s after midnight; k 0 or a restart puts the real dates back" : ", then the real countdown again");
    }
  } else if (line.startsWith("k ") && line.length() > 2 && isDigit(line[2])) {
    long n = line.substring(2).toInt();
    if (n > 0 && !timeOk) {
      Serial.println("ERROR: no network time yet, so a test kickoff cannot be set");
    } else {
      kickoffTestS = n > 0 ? nowS() + n : 0;
      testMidS = 0;                             // a k test has no midnight part
      lastPrint = 0;
      if (n == 0 && testFlipped) {              // undo a test kickoff: the mode and the stopwatch as they were
        cfg.mode = cfgBeforeTest.mode;
        cfg.swAccumS = cfgBeforeTest.swAccumS;
        cfg.swRunning = cfgBeforeTest.swRunning;
        cfg.swEpochBasis = cfgBeforeTest.swEpochBasis;
        cfg.swStartS = cfgBeforeTest.swStartS;
        cfg.swStopped = cfgBeforeTest.swStopped;
        testFlipped = false;
        saveConfig();
        Serial.println("test kickoff undone: mode and stopwatch restored");
      }
      if (n > 0) Serial.printf("TEST: the countdown now ends %ld s from now; k 0 or a restart puts the real date back\n", n);
      else Serial.println("countdown back on the real dates: the next New Year, local time; the reading 2027-01-01 01:00 Chicago time (07:00 UTC)");
    }
  } else {
    Serial.printf("ERROR: rejected '%s'; commands are x, a, r N, m N, k N, y N, n N, i N T, t N Y, s A.B.C.D, q N, w\n", line.c_str());
  }
}

// The first thing on the LEDs, within a fraction of a second of power, so there is something to see without
// waiting for the WiFi (Justin 2026-12-09: "can't wait for wifi to get power feedback"; 2026-12-10: "we need a
// full 24 point font scrolling... in Times New Roman", then "make it Blue and it is \"Division Street: America,
// by Studs Terkel\" With the title in italics... one time... slower scroll").
// The words are a picture 24 rows tall (splash_font.h, made by 2026-12-10_build_splash.py) that moves left at
// SPLASH_PX_S, once. It starts with its left edge at the left edge of the display, so the D is there at once,
// and is over when its right end has left the display (about 22 s). Each call draws the frame for the time it
// is called at; the waits in setup() call it as fast as frames can be sent (about 27 a second). The WiFi is
// joined meanwhile; the clock goes on when the pass is over, or when the join is, whichever is later.
// The panels stand apart: the space between the last column of the left one and the first of the right one is
// about 4 pixels wide (Justin 2026-12-10: "mind the gap!! its about 4 pixels"). The picture passes behind it,
// so 4 of its columns are hidden there and a letter crossing from one panel to the other keeps its shape.
// The same scroll runs again when the countdown reaches the reading (Justin 2026-12-10: "Add that scroll to
// happen when the countdown timer gets to 00:00"): splashRun, see runSplash().
// Justin 2026-12-10, after seeing it at 30 pixels a second, the clock's brightness and (30, 90, 255): "slower,
// brighter, bluer". It is drawn at the LEDs' full level whatever the brightness setting is.
const int SPLASH_PX_S = 40, SPLASH_GAP_PX = 4, SPLASH_SCALE = 255;
const uint8_t SPLASH_RGB[3] = {0, 0, 255};
// The scroll's frames go out four times as fast as the clock's. The LEDs take a new frame one after another
// as it arrives, left panel first, so at 1 MHz (37 ms a frame) the display was part old picture, part new for
// 37 of every 50 ms, and the letters seemed to smear and jump ("still interpolating", "jumping back and
// forth... nauseating"). At 4 MHz that is 9 ms. First tried 2026-12-10; the clock's own frames stay at 1 MHz.
const uint32_t SPLASH_SPI_HZ = 4000000;

// The scroll runs on the Pico's second core, by itself (2026-12-10). On the first core, between the WiFi
// join, the settings read and the serial port, it was measured at power-up skipping 17 of its 442 steps and
// drawing 31 more than 5 ms late, up to 48 ms: the letters jumped (Justin: "jumping back and forth...
// nauseating"). Here nothing else runs: each step waits for its exact moment, then sends its frame.
// One whole pixel per step, no mixing of neighboring columns (Justin: "not interpolating one full pixel per
// step!"). splashRun starts it (true at power-up) and reads false again when it is over; while it is true the
// first core sends nothing to the LEDs, see sendFrame().
volatile bool splashRun = true;

void runSplash() {
  uint32_t us0 = micros(), lateSum = 0, lateMax = 0, lateOver2 = 0, frameMax = 0;
  // The title comes in from the far right (Justin 2026-12-10: "start on the far right"): the first frame is
  // dark, the next has the title's first column in the display's last one. The last frame is dark too.
  const int lead = DW + SPLASH_GAP_PX, steps = lead + SPLASH_W;
  for (int k = 0; k <= steps; k++) {
    int off = k - lead;
    uint32_t due = us0 + (uint32_t)((uint64_t)k * 1000000 / SPLASH_PX_S);
    while ((int32_t)(micros() - due) < 0) {}
    uint32_t late = micros() - due;
    lateSum += late;
    if (late > lateMax) lateMax = late;
    if (late > 2000) lateOver2++;
    for (int y = 0; y < DH; y++)
      for (int x = 0; x < DW; x++) {
        int c = x + off + (x >= PW ? SPLASH_GAP_PX : 0);
        int v = c >= 0 && c < SPLASH_W ? SPLASH_PX[y][c] : 0;
        int a = v * SPLASH_SCALE / 255;
        uint8_t *q = spiBuf + 4 + 4 * ledOf[y][x];
        q[0] = 0xE1;
        q[1] = SPLASH_RGB[2] * a / 255;
        q[2] = SPLASH_RGB[1] * a / 255;
        q[3] = SPLASH_RGB[0] * a / 255;
        fb[y][x] = v >= 128;                // for the page's picture of the display
        fbFixed[y][x] = 3;
      }
    sendFrame(SPLASH_SPI_HZ);
    uint32_t took = micros() - due - late;
    if (took > frameMax) frameMax = took;
  }
  Serial.printf("title scroll: %d steps, %lu ms apart; drawn late by %.2f ms on average, %.2f ms at worst, %lu steps over 2 ms late; "
                "slowest frame %.1f ms\n", steps, (unsigned long)(1000 / SPLASH_PX_S), lateSum / 1000.0f / (steps + 1),
                lateMax / 1000.0f, (unsigned long)lateOver2, frameMax / 1000.0f);
}

// "Joining WiFi" (JOINING) with three dots under it, one of them big; the big one goes from right to left and
// starts over (Justin 2026-12-24: "dot, dot, DOT -> dot, DOT, dot -> DOT, dot, dot -> beginning"). It stays for
// the first half of a step and fades over to the next dot in the second half; jumping there in one go looked
// jerky. On the second core like the title, so nothing the WiFi does can hold a frame up.
const uint32_t JOIN_STEP_MS = 800;
const uint32_t JOIN_FRAME_US = 16667;       // 60 frames a second; one takes 9 ms to send
volatile bool joinRun = false, joinBusy = false;

void drawJoining(uint32_t ms) {
  uint32_t t = ms % (3 * JOIN_STEP_MS);
  int from = 2 - t / JOIN_STEP_MS, to = (from + 2) % 3;
  float f = (float)(t % JOIN_STEP_MS) / JOIN_STEP_MS * 2 - 1;
  f = f < 0 ? 0 : f * f * (3 - 2 * f);
  for (int y = 0; y < DH; y++)
    for (int x = 0; x < DW; x++) {
      int v = x < PW && JOINING[y][x] == '#' ? 255 : 0;
      for (int k = 0; k < 3; k++) {
        int dx = abs(2 * x + 1 - 2 * (7 + 5 * k)), dy = abs(2 * y + 1 - 2 * 19);   // half pixels from the dot's center
        if (dx > 3 || dy > 3) continue;
        float w = k == from ? 1 - f : k == to ? f : 0;
        v = dx <= 1 && dy <= 1 ? 255 : (int)(255 * w * w + 0.5f);   // the middle 2 x 2 is always lit, the ring around it fades
      }
      uint8_t *q = spiBuf + 4 + 4 * ledOf[y][x];
      q[0] = 0xE1;
      q[1] = SPLASH_RGB[2] * v / 255;
      q[2] = SPLASH_RGB[1] * v / 255;
      q[3] = SPLASH_RGB[0] * v / 255;
      fb[y][x] = v >= 64;                   // for the page's picture of the display
      fbFixed[y][x] = 6;
    }
  sendFrame(SPLASH_SPI_HZ);
}

// Second core: one frame after another while joinRun is on
void runJoining() {
  uint32_t t0 = millis(), due = micros(), last = due, gapMax = 0, frames = 0;
  while (joinRun) {
    while ((int32_t)(micros() - due) < 0) {}
    uint32_t now = micros();
    if (frames && now - last > gapMax) gapMax = now - last;
    last = now;
    drawJoining(millis() - t0);
    frames++;
    due += JOIN_FRAME_US;
    if ((int32_t)(micros() - due) > (int32_t)JOIN_FRAME_US) due = micros();   // held up: do not rush to catch up
  }
  Serial.printf("\n\"Joining WiFi\" shown for %.1f s: %lu frames, longest time between two %.1f ms (%.1f ms wanted)\n",
                (millis() - t0) / 1000.0f, (unsigned long)frames, gapMax / 1000.0f, JOIN_FRAME_US / 1000.0f);
}

// First core: ends it and waits until the second core has let go of the LEDs
void stopJoining() {
  joinRun = false;
  __dmb();
  while (joinBusy) delay(1);
}

// The second core: the LED chain is set up here so the title starts at once, whatever the first core is doing
void setup1() {
  buildMap();
  SPI1.setSCK(26);
  SPI1.setTX(27);
  SPI1.begin();
}
void loop1() {
  if (splashRun) { runSplash(); splashRun = false; }
  joinBusy = true;
  __dmb();
  if (joinRun) runJoining();
  joinBusy = false;
  delay(1);
}

// The Pico's own LED during power-up, changing every second like it does once the clock runs (Justin
// 2026-12-09: "start the one hz flash first thing"). Called from the waits in setup(), which block loop().
void bootBlink() { digitalWrite(LED_BUILTIN, (millis() / 1000) % 2 == 0); }

void setup() {
  pinMode(LED_BUILTIN, OUTPUT);
  digitalWrite(LED_BUILTIN, HIGH);
  Serial.begin(115200);
  Serial.setTimeout(50);
  while (millis() < 2000) { bootBlink(); delay(20); }   // 2 s: time to open the serial monitor
  Serial.println("reading clock firmware built " BUILD_STAMP);
  {
    time_t b0 = (time_t)buildS(), b1 = (time_t)(buildS() + ERA_S - 1);
    struct tm t0, t1;
    gmtime_r(&b0, &t0);
    gmtime_r(&b1, &t1);
    Serial.printf("times are read as %04d-%02d-%02d to %04d-%02d-%02d (UTC): a day before the build, and 2^32 s on\n",
                  t0.tm_year + 1900, t0.tm_mon + 1, t0.tm_mday, t1.tm_year + 1900, t1.tm_mon + 1, t1.tm_mday);
  }
  loadConfig();
  bool apOnce = watchdog_hw->scratch[0] == AP_ONCE_MARK;
  watchdog_hw->scratch[0] = 0;
  if (apOnce) Serial.println("serial a: skipping the saved WiFi this once");
  bool joined = !apOnce && cfg.ssid[0] && joinWifi();
  while (splashRun) { bootBlink(); delay(5); }   // the title always goes by once, whole
  if (joined) { startBootQr(); startClock(); holdBootQr(); }
  else startAccessPoint();
}

void loop() {
  uint32_t ms = millis();
  if (Serial.available()) serialCommand(Serial.readStringUntil('\n'));
  // One call moves a request one step (accept, read and answer, close), and a pass of loop() can take 40 ms
  // when it sends a frame to the LEDs. Several calls here let a request that has fully arrived finish in one
  // pass; the page's picture of the display asks for /px many times a second (2026-12-06).
  for (int k = 0; k < 4; k++) server.handleClient();
  if (apMode || offline) {
    dns.processNextRequest();
    int phones = WiFi.softAPgetStationNum();
    if (phones > 0) apAloneMs = ms;
    if (apMode && !cfg.wifiOnly && ms - apAloneMs > AP_ALONE_MS) {
      Serial.printf("no phone on the access point for %lu s: running without WiFi, with no time until a phone gives it\n",
                    (unsigned long)(AP_ALONE_MS / 1000));
      startOffline();
    }
    // nothing to lose (no time given, no stopwatch running) and a saved network to try
    if (cfg.ssid[0] && !timeOk && !cfg.swRunning && ms - apStart > AP_RETRY_MS && phones == 0) {
      Serial.println("access point timed out, restarting to try the saved WiFi again");
      delay(200);
      rp2040.reboot();
    }
  } else {
    MDNS.update();
    if (!bootQrUntilMs && (int32_t)(ms - nextOffsetMs) >= 0 && WiFi.status() == WL_CONNECTED) fetchOffset();
    if (!bootQrUntilMs && weatherDue()) fetchWeather();
    if (!timeOk && clockSet()) { timeOk = true; swRebase(); }
  }
  bgActive = apMode ? 0 : cfg.bg;
  fontActive = cfg.font;
  static int shownLevel = -1;
  int level = apMode || bootQrUntilMs ? DIM_DAY_DEFAULT : activeLevel();   // setup and boot codes always at the default level
  if (level != shownLevel) {
    Serial.printf("brightness now %d%%%s\n", level, apMode ? "" : isNight() ? " (night)" : " (day)");
    shownLevel = level;
    scale = levelToScale(level);
    lastPrint = 0;
  }
  transDown = cfg.mode == 2;                  // countdown digits roll down, see "Digit transitions"
  if (joinTestUntilMs) {                       // serial j
    if ((int32_t)(ms - joinTestUntilMs) < 0) return;   // the second core is drawing: nothing else does
    joinTestUntilMs = 0;
    stopJoining();
    transReset();
    lastPrint = 0;
    Serial.println("joining text test over");
  }
  static bool splashWas = false;
  if (splashRun) { splashWas = true; return; }   // the title is going by: nothing else is drawn until it has
  if (splashWas) {
    splashWas = false;
    transReset();
    lastPrint = 0;
    Serial.println("title scroll over");
  }
  static uint32_t lastFrame = 0;
  static bool scrolling = false;
  if (scrolling || transRunning()) {          // a digit is scrolling: frames as fast as they can be sent
    composeFrame(millis());                   // the pass after the last scroll ends draws the finished face
    showDisplay();
    lastFrame = ms;
    scrolling = transRunning();
  }
  if (celebOn && lastPrint != 0 && ms - lastFrame >= CELEB_FRAME_MS) {   // the New Year celebration: its own frames
    lastFrame = ms;
    drawCeleb(ms);
  } else if (!celebOn && bgActive && lastPrint != 0 && ms - lastFrame >= BG_FRAME_MS) {   // keep the pattern moving between the 1 s updates
    lastFrame = ms;
    showDisplay();
  }
  // Once a second. The countdown instead redraws when the clock's second changes, so its last seconds and
  // the switch to the timer land on the second, not up to a second late. Clock mode does the same, so the
  // seconds it shows never skip or repeat a value.
  static int64_t lastSec = 0;
  bool due = ms - lastPrint >= 1000 || lastPrint == 0;
  if (!apMode && (cfg.mode == 2 || cfg.mode == 0) && timeOk) due = lastPrint == 0 || nowS() != lastSec;
  if (due) {
    transJump = lastPrint == 0;                 // asked for by a button or setting: digits may roll several steps
    celebOn = false;                            // set again below while the celebration is on
    lastPrint = ms ? ms : 1;
    lastSec = nowS();
    digitalWrite(LED_BUILTIN, !digitalRead(LED_BUILTIN));
    if (bootQrUntilMs && !apMode) {
      if ((int32_t)(ms - bootQrUntilMs) < 0) { drawBootQr(); return; }
      bootQrUntilMs = 0;
      lastPrint = 0;                            // the level may change now; come back and draw the clock
      return;
    }
    if (qrTestUntilMs && !apMode) {
      if ((int32_t)(ms - qrTestUntilMs) < 0) {
        bool page = ((qrTestUntilMs - ms) / 5000) % 2 == 0;   // no phone can join in the test: swap every 5 s, page code last
        drawSetupQr(page);
        Serial.printf("QR test: showing the %s code (the access point is NOT up, so joining will fail)\n", page ? "setup page" : "join");
        return;
      }
      qrTestUntilMs = 0;
      Serial.println("QR test over");
    }
    if (apMode) drawSetupQr(WiFi.softAPgetStationNum() > 0);   // resent every second, so a panel plugged in late still shows it
    if (apMode) {
      Serial.printf("setup: access point '%s', %d phone(s) joined\n", AP_NAME, WiFi.softAPgetStationNum());
    } else if (cfg.mode == 1) {
      uint32_t el;
      if (!swElapsed(el)) {
        Serial.println("stopwatch --:-- (waiting for the network time after a restart)");
        drawFace(-1, 0, cfg.reader);
      } else {
        if (el >= 360000) Serial.println("ERROR: stopwatch past 99:59, the display shows it modulo 100 hours");
        if (el < 3600) drawFace(el / 60, el % 60, cfg.reader);          // first hour: minutes and seconds
        else drawFace(el / 3600 % 100, el / 60 % 60, cfg.reader);       // after that: hours and minutes
        Serial.printf("stopwatch %02lu:%02lu:%02lu %s  reader %ld%s\n", (unsigned long)(el / 3600), (unsigned long)(el / 60 % 60),
                      (unsigned long)(el % 60), cfg.swRunning ? "running" : cfg.swStopped ? "stopped" : cfg.swAccumS ? "paused" : "at zero", (long)cfg.reader,
                      WiFi.status() == WL_CONNECTED ? "" : "  WIFI DOWN");
      }
    } else if (cfg.mode == 2) {
      if (testMidS && !kickoffTestS && nowS() >= testMidS + TEST_CELEB_S) {
        testMidS = 0;
        Serial.println("TEST over: the real countdown is back");
      }
      Cd c = {};
      if (timeOk) c = cdNow();
      if (!timeOk) {
        Serial.println("countdown --:-- (no time yet)");
        drawFace(-1, 0, cfg.reader);
      } else if (c.kick) {
        // kickoff: the stopwatch, reset and running from the kickoff moment itself, becomes the reading timer
        bool test = kickoffTestS != 0;
        if (test) { cfgBeforeTest = cfg; testFlipped = true; }
        else cfg.kickDone = 1;                  // once: after this the countdown just goes on to the next New Year
        cfg.mode = 1;
        cfg.swAccumS = 0;
        cfg.swRunning = 1;
        cfg.swStopped = 0;
        cfg.swEpochBasis = 1;
        cfg.swStartS = (uint32_t)kickoffUtc();
        if (!test) saveConfig();                // a test timer stays out of flash; k 0 undoes it
        Serial.printf("KICKOFF%s: countdown done, stopwatch started from 00:00 (%ld s ago)%s\n", test ? " (TEST)" : "", c.left,
                      test ? "; send k 0 to end the test" : "");
        kickoffTestS = 0;
        testMidS = 0;
        drawFace(0, 0, cfg.reader);
        splashRun = true;                       // the title goes by first; the timer is already counting behind it
        Serial.println("title scroll started");
        if (c.left > 0) lastPrint = 0;          // picked after the moment: show the timer's real value at once
      } else {
        if (c.ph == 1) { celebOn = true; celebYear = c.year; celebFlash = c.flash; drawCeleb(ms); }
        else drawFace(c.a, c.b, cfg.reader);
        Serial.printf("countdown%s: %s, %ldd %02ld:%02ld:%02ld left in it, showing %02d:%02d  reader %ld%s\n",
                      kickoffTestS || testMidS ? " (TEST)" : "",
                      c.ph == 0 ? "to the New Year" : c.ph == 1 ? "NEW YEAR celebration" : "to the reading",
                      c.left / 86400, c.left / 3600 % 24, c.left / 60 % 60, c.left % 60, c.a, c.b, (long)cfg.reader,
                      WiFi.status() == WL_CONNECTED ? "" : "  WIFI DOWN");
      }
    } else if (!timeOk) {
      Serial.println("--:--:-- (no time yet)");
      drawFace(-1, 0, cfg.reader, 100);
    } else {
      time_t local = (time_t)(nowS() + activeOffset());
      int sod = (int)(((local % 86400) + 86400) % 86400);
      int h24 = sod / 3600;
      if (cfg.hour12) drawFace((h24 + 11) % 12 + 1, sod / 60 % 60, cfg.reader, sod % 60, h24 >= 12);
      else drawFace(h24, sod / 60 % 60, cfg.reader, sod % 60);
      struct tm tm;
      gmtime_r(&local, &tm);
      Serial.printf("%04d-%02d-%02d %02d:%02d:%02d  reader %ld  offset %+ld s (%s)%s\n", tm.tm_year + 1900, tm.tm_mon + 1, tm.tm_mday,
                    sod / 3600, sod / 60 % 60, sod % 60, (long)cfg.reader, (long)activeOffset(),
                    offline ? "from a device, no network" : cfg.tzAuto ? (offsetOk ? "auto" : "auto, saved, not confirmed") : "manual",
                    WiFi.status() == WL_CONNECTED ? "" : "  WIFI DOWN");
    }
  }
}
