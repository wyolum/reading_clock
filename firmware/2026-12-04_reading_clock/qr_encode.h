// 2026-12-06 QR encoder that runs on the clock, for the page address shown at boot (the address is only
// known once the WiFi has given one, so it cannot be a table like qr_setup.h).
// Same code as 2026-12-05_build_setup_qr.py, in C++: version 1 (21 x 21), error correction L, alphanumeric
// mode only: digits, capital letters and " $%*+-./:", at most 25 characters. Lower case letters are sent
// as capitals, which is fine for HTTP:// and a numeric address.
// Checked on the Mac against qr_setup.h: qrEncode("HTTP://192.168.42.1") gives QR_PAGE bit for bit.
#pragma once
#include <ctype.h>
#include <math.h>
#include <stdint.h>
#include <string.h>

namespace qr1 {
const int N = 21, DATA_CW = 19, EC_CW = 7;
const char ALNUM[] = "0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ $%*+-./:";

inline uint8_t gfMul(uint8_t a, uint8_t b) {
  int r = 0;
  for (int i = 0; i < 8; i++) if ((b >> i) & 1) r ^= a << i;
  for (int i = 14; i > 7; i--) if ((r >> i) & 1) r ^= 0x11D << (i - 8);
  return (uint8_t)r;
}

inline bool maskAt(int m, int x, int y) {
  switch (m) {
    case 0: return (x + y) % 2 == 0;
    case 1: return y % 2 == 0;
    case 2: return x % 3 == 0;
    case 3: return (x + y) % 3 == 0;
    case 4: return (x / 3 + y / 2) % 2 == 0;
    case 5: return x * y % 2 + x * y % 3 == 0;
    case 6: return (x * y % 2 + x * y % 3) % 2 == 0;
    default: return ((x + y) % 2 + x * y % 3) % 2 == 0;
  }
}

// the standard's rules 1, 2 and 4 (not 3, finder look-alikes), as in the Python
inline int penalty(const bool m[N][N]) {
  int p = 0, darkCount = 0;
  for (int dir = 0; dir < 2; dir++)
    for (int a = 0; a < N; a++) {
      int run = 1;
      for (int b = 1; b < N; b++) {
        bool cur = dir ? m[b][a] : m[a][b], prev = dir ? m[b - 1][a] : m[a][b - 1];
        run = cur == prev ? run + 1 : 1;
        p += run == 5 ? 3 : run > 5 ? 1 : 0;
      }
    }
  for (int y = 0; y < N - 1; y++)
    for (int x = 0; x < N - 1; x++)
      if (m[y][x] == m[y + 1][x] && m[y][x] == m[y][x + 1] && m[y][x] == m[y + 1][x + 1]) p += 3;
  for (int y = 0; y < N; y++) for (int x = 0; x < N; x++) darkCount += m[y][x];
  p += 10 * (int)floor(fabs(darkCount * 100.0 / (N * N) - 50.0) / 5.0);
  return p;
}
}  // namespace qr1

// rows[y]: bit 20 is the left column, 1 = dark module, as in qr_setup.h.
// False, with rows untouched, if text is empty, longer than 25, or has a character the mode cannot carry.
inline bool qrEncode(const char *text, uint32_t rows[21]) {
  using namespace qr1;
  int len = strlen(text);
  if (len < 1 || len > 25) return false;
  int val[25];
  for (int i = 0; i < len; i++) {
    const char *p = strchr(ALNUM, toupper((unsigned char)text[i]));
    if (!p || !*p) return false;
    val[i] = p - ALNUM;
  }
  uint8_t cw[DATA_CW + EC_CW];
  memset(cw, 0, sizeof(cw));
  int nb = 0;
  auto put = [&](int v, int n) { for (int i = n - 1; i >= 0; i--, nb++) if ((v >> i) & 1) cw[nb / 8] |= 0x80 >> (nb % 8); };
  put(2, 4);                                  // alphanumeric mode
  put(len, 9);
  for (int i = 0; i + 1 < len; i += 2) put(val[i] * 45 + val[i + 1], 11);
  if (len % 2) put(val[len - 1], 6);
  int cap = DATA_CW * 8;
  if (nb > cap) return false;
  nb += cap - nb < 4 ? cap - nb : 4;          // terminator
  nb = (nb + 7) / 8 * 8;
  for (int i = nb / 8, k = 0; i < DATA_CW; i++, k++) cw[i] = k % 2 ? 0x11 : 0xEC;

  uint8_t gen[EC_CW + 1] = {1}, root = 1;     // product of (x - a^i), highest power first
  for (int i = 0; i < EC_CW; i++) {
    uint8_t g2[EC_CW + 1];
    for (int j = 0; j <= i + 1; j++) g2[j] = (j <= i ? gen[j] : 0) ^ gfMul(j > 0 ? gen[j - 1] : 0, root);
    memcpy(gen, g2, i + 2);
    root = gfMul(root, 2);
  }
  uint8_t rem[EC_CW];
  memset(rem, 0, sizeof(rem));
  for (int i = 0; i < DATA_CW; i++) {
    uint8_t f = cw[i] ^ rem[0];
    for (int j = 0; j < EC_CW - 1; j++) rem[j] = rem[j + 1];
    rem[EC_CW - 1] = 0;
    for (int j = 0; j < EC_CW; j++) rem[j] ^= gfMul(gen[j + 1], f);
  }
  memcpy(cw + DATA_CW, rem, EC_CW);

  bool dark[N][N], func[N][N];
  memset(dark, 0, sizeof(dark));
  memset(func, 0, sizeof(func));
  const int fc[3][2] = {{3, 3}, {N - 4, 3}, {3, N - 4}};      // finders with their separators
  for (int k = 0; k < 3; k++)
    for (int dy = -4; dy <= 4; dy++)
      for (int dx = -4; dx <= 4; dx++) {
        int x = fc[k][0] + dx, y = fc[k][1] + dy;
        if (x < 0 || x >= N || y < 0 || y >= N) continue;
        int d = abs(dx) > abs(dy) ? abs(dx) : abs(dy);
        dark[y][x] = d != 2 && d != 4;
        func[y][x] = true;
      }
  for (int i = 8; i < N - 8; i++) {                           // timing
    dark[6][i] = dark[i][6] = i % 2 == 0;
    func[6][i] = func[i][6] = true;
  }
  for (int i = 0; i < 9; i++) func[8][i] = func[i][8] = true; // format areas, and the dark module
  for (int i = N - 8; i < N; i++) func[8][i] = func[i][8] = true;
  int total = (DATA_CW + EC_CW) * 8, i = 0;
  for (int right = N - 1; right >= 1; right -= 2) {
    if (right == 6) right = 5;
    for (int vert = 0; vert < N; vert++)
      for (int j = 0; j < 2; j++) {
        int x = right - j, y = ((right + 1) & 2) == 0 ? N - 1 - vert : vert;
        if (!func[y][x] && i < total) { dark[y][x] = (cw[i / 8] >> (7 - i % 8)) & 1; i++; }
      }
  }
  if (i != total) return false;

  bool best[N][N];
  int bestP = -1;
  for (int mask = 0; mask < 8; mask++) {
    bool m[N][N];
    for (int y = 0; y < N; y++)
      for (int x = 0; x < N; x++) m[y][x] = dark[y][x] ^ (!func[y][x] && maskAt(mask, x, y));
    int data = (1 << 3) | mask, r = data;                     // level L is 01
    for (int k = 0; k < 10; k++) r = (r << 1) ^ ((r >> 9) * 0x537);
    int f = ((data << 10) | r) ^ 0x5412;
    // not named bit: Arduino.h has a macro bit(b), which silently took its place (2026-12-06)
    auto fmtBit = [&](int k) { return (bool)((f >> k) & 1); };
    for (int k = 0; k < 6; k++) m[k][8] = fmtBit(k);
    m[7][8] = fmtBit(6); m[8][8] = fmtBit(7); m[8][7] = fmtBit(8);
    for (int k = 9; k < 15; k++) m[8][14 - k] = fmtBit(k);
    for (int k = 0; k < 8; k++) m[8][N - 1 - k] = fmtBit(k);
    for (int k = 8; k < 15; k++) m[N - 15 + k][8] = fmtBit(k);
    m[N - 8][8] = true;
    int p = penalty(m);
    if (bestP < 0 || p < bestP) { bestP = p; memcpy(best, m, sizeof(best)); }
  }
  for (int y = 0; y < N; y++) {
    rows[y] = 0;
    for (int x = 0; x < N; x++) if (best[y][x]) rows[y] |= 1u << (N - 1 - x);
  }
  return true;
}
