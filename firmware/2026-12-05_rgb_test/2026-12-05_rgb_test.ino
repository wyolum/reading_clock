// 2026-12-05 Carrier test: every LED red, then green, then blue, over and over.
// For checking a newly built ULTiM8x8 carrier and its tiles. Pico 2 or Pico 2 W
// (no WiFi used). GP26 (pin 31) -> clock, GP27 (pin 32) -> data, hardware SPI1,
// as on the carrier and in the reading clock firmware.
//
// It clocks out enough data for two carriers in a chain (2 x 576 APA102), so a
// single carrier, a single tile, or both panels of the reading clock all light.
// Brightness is the lowest there is: global 1/31, level 1 of 255 (Justin, 2026-12-05: "very, very, very low power").
// The lit color then adds about 3 mA over 1152 LEDs; the idle current of the LED chips is what is left.
//
// Serial at 115200 prints the color each time it changes.
#include <SPI.h>

const int NLED = 2 * 576;                   // two carriers of 9 tiles of 64
const int END_BYTES = (NLED + 15) / 16;
const uint32_t SPI_HZ = 1000000;
const int LEVEL = 1;                        // 0 to 255, at the fixed 1/31 global brightness
const uint32_t HOLD_MS = 1500;              // time on each color

uint8_t spiBuf[4 + 4 * NLED + END_BYTES];

void fill(int r, int g, int b) {
  memset(spiBuf, 0x00, 4);
  for (int k = 0; k < NLED; k++) {
    uint8_t *q = spiBuf + 4 + 4 * k;
    q[0] = 0xE1;
    q[1] = b;
    q[2] = g;
    q[3] = r;
  }
  memset(spiBuf + 4 + 4 * NLED, 0xFF, END_BYTES);
  SPI1.beginTransaction(SPISettings(SPI_HZ, MSBFIRST, SPI_MODE0));
  SPI1.transfer(spiBuf, nullptr, sizeof(spiBuf));   // transfer() may overwrite the buffer; fill() rebuilds it each time
  SPI1.endTransaction();
}

void setup() {
  Serial.begin(115200);
  SPI1.setSCK(26);
  SPI1.setTX(27);
  SPI1.begin();
}

void loop() {
  const char *name[3] = {"red", "green", "blue"};
  for (int c = 0; c < 3; c++) {
    Serial.printf("carrier test: %s\n", name[c]);
    uint32_t t0 = millis();
    while (millis() - t0 < HOLD_MS) {       // resent every 100 ms, so a tile plugged in late still lights
      fill(c == 0 ? LEVEL : 0, c == 1 ? LEVEL : 0, c == 2 ? LEVEL : 0);
      delay(100);
    }
  }
}
