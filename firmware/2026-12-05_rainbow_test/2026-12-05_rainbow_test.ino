// 2026-12-05 Rainbow test: a slow rainbow running along the LED chain of two
// ULTiM8x8 carriers (2 x 576 APA102). Pico 2 or Pico 2 W (no WiFi used).
// GP26 (pin 31) -> clock, GP27 (pin 32) -> data, hardware SPI1, as in the
// reading clock firmware.
//
// Very dim: global 1/31, and red + green + blue of a pixel always add up to
// PEAK (of 255). The lit color then draws about 20 mA * PEAK / (31 * 255) per
// LED, 25 mA over all 1152 at PEAK = 8.
// The hue follows the chain index, not the x, y position, so the bands turn
// around wherever the chain does. One rainbow per SPAN LEDs.
//
// Serial at 115200 prints a line every 5 s.
#include <SPI.h>

const int NLED = 2 * 576;                   // two carriers of 9 tiles of 64
const int END_BYTES = (NLED + 15) / 16;
const uint32_t SPI_HZ = 1000000;
const int PEAK = 8;                         // 1 to 255, at the fixed 1/31 global brightness
const int SPAN = 192;                       // LEDs per rainbow: three tiles
const uint32_t FRAME_MS = 50;               // the rainbow moves one hue step per frame

uint8_t spiBuf[4 + 4 * NLED + END_BYTES];

// hue 0 to 767: red -> green -> blue -> red; r + g + b = PEAK
void hueRgb(int hue, uint8_t &r, uint8_t &g, uint8_t &b) {
  int seg = hue / 256, f = hue % 256;
  int up = (PEAK * f + 128) / 256, down = PEAK - up;
  if (seg == 0)      { r = down; g = up;   b = 0; }
  else if (seg == 1) { r = 0;    g = down; b = up; }
  else               { r = up;   g = 0;    b = down; }
}

void setup() {
  Serial.begin(115200);
  SPI1.setSCK(26);
  SPI1.setTX(27);
  SPI1.begin();
}

void loop() {
  static int phase = 0;
  static uint32_t lastPrint = 0;
  memset(spiBuf, 0, 4);
  for (int i = 0; i < NLED; i++) {
    uint8_t r, g, b;
    hueRgb((i * 768 / SPAN + phase) % 768, r, g, b);
    uint8_t *q = spiBuf + 4 + 4 * i;
    q[0] = 0xE1; q[1] = b; q[2] = g; q[3] = r;
  }
  memset(spiBuf + 4 + 4 * NLED, 0xFF, END_BYTES);
  SPI1.beginTransaction(SPISettings(SPI_HZ, MSBFIRST, SPI_MODE0));
  SPI1.transfer(spiBuf, nullptr, sizeof(spiBuf));
  SPI1.endTransaction();
  phase = (phase + 768 - 8) % 768;          // bands move toward the end of the chain
  if (millis() - lastPrint >= 5000) {
    lastPrint = millis();
    Serial.printf("rainbow test: peak %d of 255, %d LEDs\n", PEAK, NLED);
  }
  delay(FRAME_MS);
}
