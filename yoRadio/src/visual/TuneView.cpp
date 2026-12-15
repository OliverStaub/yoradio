#include "visualconfig.h"
#if VISUAL_PLAYER
#include <math.h>
#include <string.h>
#include "TuneView.h"
#include <Fonts/FreeSansBold18pt7b.h>
#include <Fonts/FreeSansBold12pt7b.h>
#include <Fonts/FreeSansBold9pt7b.h>

namespace visual {

static constexpr int SW = 2 * VIS_SCREEN_R;   // screen width = height
static constexpr int MAXC = 64;               // chars of a station name we lay out

/* ---------- text: UTF-8 -> font chars (+ umlaut dots) ---------- */
struct Glyphs { char c[MAXC + 1]; bool dots[MAXC]; uint8_t n; };

// The Adafruit fonts are 7-bit ASCII. Map the Latin-1 letters station names use;
// ä/ö/ü/ë/ï get their base letter plus two dots drawn by hand.
static void toGlyphs(const char* s, Glyphs& g) {
  g.n = 0;
  const uint8_t* p = (const uint8_t*)s;
  auto put = [&](char ch, bool dots) { if (g.n < MAXC) { g.c[g.n] = ch; g.dots[g.n] = dots; g.n++; } };
  while (*p && g.n < MAXC) {
    uint8_t b = *p++;
    if (b < 0x80) { put((char)b, false); continue; }
    if (b == 0xC3 && *p) {
      uint8_t x = *p++;
      switch (x) {
        case 0xA4: put('a', true); break;  case 0x84: put('A', true); break;
        case 0xB6: put('o', true); break;  case 0x96: put('O', true); break;
        case 0xBC: put('u', true); break;  case 0x9C: put('U', true); break;
        case 0xAB: put('e', true); break;  case 0xAF: put('i', true); break;
        case 0x9F: put('s', false); put('s', false); break;          // ß
        case 0xA0: case 0xA1: case 0xA2: put('a', false); break;     // à á â
        case 0xA8: case 0xA9: case 0xAA: put('e', false); break;     // è é ê
        case 0xAC: case 0xAD: case 0xAE: put('i', false); break;     // ì í î
        case 0xB2: case 0xB3: case 0xB4: put('o', false); break;     // ò ó ô
        case 0xB9: case 0xBA: case 0xBB: put('u', false); break;     // ù ú û
        case 0xA7: put('c', false); break;                           // ç
        case 0x89: put('E', false); break;                           // É
        default:   put('?', false); break;
      }
      continue;
    }
    while ((*p & 0xC0) == 0x80) p++;                                  // skip other multibyte chars
    put('?', false);
  }
  g.c[g.n] = 0;
}

static const GFXglyph* glyph(const GFXfont* f, char ch) {
  uint8_t c = (uint8_t)ch;
  if (c < f->first || c > f->last) c = '?';
  return &f->glyph[c - f->first];
}
static int textW(const GFXfont* f, const Glyphs& g, int from, int to) {
  int w = 0;
  for (int i = from; i < to; i++) w += glyph(f, g.c[i])->xAdvance;
  return w;
}

// Greedy word wrap into at most maxLines lines of maxW px. Returns false if it doesn't fit.
struct Line { uint8_t from, to; };
static bool wrap(const GFXfont* f, const Glyphs& g, int maxW, int maxLines, Line* out, int& nLines) {
  nLines = 0;
  int i = 0;
  while (i < g.n) {
    while (i < g.n && g.c[i] == ' ') i++;                             // no leading spaces
    if (i >= g.n) break;
    int start = i, lastFit = -1, j = i;
    while (j <= g.n) {
      if (j == g.n || g.c[j] == ' ') {
        if (textW(f, g, start, j) <= maxW) lastFit = j; else break;
        if (j == g.n) break;
      }
      j++;
    }
    if (lastFit < 0) return false;                                    // one word is wider than a line
    if (nLines >= maxLines) return false;
    out[nLines++] = { (uint8_t)start, (uint8_t)lastFit };
    i = lastFit;
  }
  return nLines > 0;
}

void TuneView::_layout(const char* utf8, uint16_t idx, uint16_t count) {
  if (!_mask) _mask = new GFXcanvas1(SW, SW);
  if (!_mask->getBuffer()) return;
  _mask->fillScreen(0);
  Glyphs g; toGlyphs(utf8 ? utf8 : "", g);

  // Big font on up to 2 lines, else small font on up to 3 lines (small font always draws, even if clipped).
  const GFXfont* fonts[2] = { &FreeSansBold18pt7b, &FreeSansBold12pt7b };
  const int maxLines[2] = { 2, 3 };
  const int maxW = SW - 2 * _cfg.margin;
  Line lines[4]; int nLines = 0; const GFXfont* f = fonts[1];
  for (int k = 0; k < 2; k++) {
    if (wrap(fonts[k], g, maxW, maxLines[k], lines, nLines)) { f = fonts[k]; break; }
    if (k == 1) { lines[0] = { 0, g.n }; nLines = 1; }               // nothing fits: one clipped line
  }

  // "3 / 26" line under the name, in a small font. It counts into the centred block.
  const GFXfont* fc = &FreeSansBold9pt7b;
  const bool showCount = _cfg.showCount && idx > 0 && count > 0;
  const int countGap = 12, countCap = -glyph(fc, '0')->yOffset;
  Glyphs cg; cg.n = 0;
  if (showCount) { char b[16]; snprintf(b, sizeof(b), "%u / %u", idx, count); toGlyphs(b, cg); }

  const int capH = -glyph(f, 'H')->yOffset;
  const int lineH = f->yAdvance;
  const int blockH = capH + (nLines - 1) * lineH + (showCount ? countGap + countCap : 0);
  int base = VIS_SCREEN_R - blockH / 2 + capH + _cfg.textY;
  const int dot = (f == fonts[0]) ? 4 : 3;
  _mask->setFont(f);
  _mask->setTextWrap(false);
  _mask->setTextColor(1);
  for (int l = 0; l < nLines; l++, base += lineH) {
    int x = (SW - textW(f, g, lines[l].from, lines[l].to)) / 2;
    for (int i = lines[l].from; i < lines[l].to; i++) {
      const GFXglyph* gl = glyph(f, g.c[i]);
      _mask->drawChar(x, base, g.c[i], 1, 0, 1);
      if (g.dots[i]) {                                                // two dots above the letter
        int cx = x + gl->xOffset + gl->width / 2;
        int top = base + gl->yOffset - dot - 2;
        int sp = gl->width / 4 + 1;
        _mask->fillRect(cx - sp - dot, top, dot, dot, 1);
        _mask->fillRect(cx + sp, top, dot, dot, 1);
      }
      x += gl->xAdvance;
    }
  }
  if (showCount) {
    _mask->setFont(fc);
    int y = base - lineH + countGap + countCap;               // base already stepped past the last line
    int x = (SW - textW(fc, cg, 0, cg.n)) / 2;
    for (int i = 0; i < cg.n; i++) { _mask->drawChar(x, y, cg.c[i], 1, 0, 1); x += glyph(fc, cg.c[i])->xAdvance; }
  }
}

// Liquid height (px from the bottom) for a level 0..1. With areaFill the level is the share of the
// circle's area, so the first percent doesn't hide as a thin sliver at the round bottom.
static float fillHeight(float level, bool area) {
  const float R = VIS_SCREEN_R, D = 2 * R;
  if (level <= 0) return 0;
  if (level >= 1) return D;
  if (!area) return level * D;
  const float want = level * (float)M_PI * R * R;
  float lo = 0, hi = D;
  for (int i = 0; i < 20; i++) {                              // bisection on the circular segment area
    float h = 0.5f * (lo + hi), d = R - h;
    float a = R * R * acosf(d / R) - d * sqrtf(fmaxf(0, R * R - d * d));
    if (a < want) lo = h; else hi = h;
  }
  return 0.5f * (lo + hi);
}

/* ---------- state ---------- */
void TuneView::setStation(const char* name, uint16_t idx, uint16_t count, int8_t dir) {
  _layout(name, idx, count);
  if (dir) _tiltV += dir * _cfg.slosh * 2.0f * (float)M_PI * _cfg.sloshHz;   // kick: swings to about ±slosh
  _phase = BROWSING; _t = 0; _hold = 0; _done = false;               // level keeps its value: drains smoothly
}

void TuneView::setPhase(Phase p) {
  if (p == _phase) return;
  _phase = p; _t = 0; _hold = 0;
}

void TuneView::begin(const ViewArea& area) { (void)area; _done = false; }

void TuneView::update(const float* bands, uint8_t n, float dt) {
  (void)bands; (void)n;
  if (dt <= 0) return;
  _t += dt;
  _wave += dt * _cfg.waveSpeed * 2.0f * (float)M_PI;
  if (_wave > 1000.0f) _wave -= 2.0f * (float)M_PI * 159.0f;

  float target = 0;
  switch (_phase) {
    case BROWSING:   target = 0; break;
    case CONNECTING: target = _cfg.connectMax * (1.0f - expf(-_t / _cfg.connectTau)); break;
    case CONNECTED:  target = _cfg.connectedLvl; break;
    case PLAYING:    target = 1.03f; break;                           // a bit over, so it really reaches the top
    case FAILED:     target = 0; break;
  }
  if (_phase == CONNECTED && _level > target) target = _level;        // never sink while waiting for audio
  // critically damped spring: smooth, no overshoot
  const float w = 2.0f * (float)M_PI * _cfg.fillHz;
  _vel += (w * w * (target - _level) - 2.0f * w * _vel) * dt;
  _level += _vel * dt;
  if (_level < 0) { _level = 0; if (_vel < 0) _vel = 0; }
  if (_level > 1) { _level = 1; if (_vel > 0) _vel = 0; }
  // slosh: damped spring pulling the tilt back to flat
  const float ws = 2.0f * (float)M_PI * _cfg.sloshHz;
  _tiltV += (-ws * ws * _tilt - 2.0f * _cfg.sloshDamp * ws * _tiltV) * dt;
  _tilt += _tiltV * dt;
  if (_tilt > 3 * _cfg.slosh) _tilt = 3 * _cfg.slosh;
  if (_tilt < -3 * _cfg.slosh) _tilt = -3 * _cfg.slosh;

  if (_phase == PLAYING && _level >= 0.995f) { _hold += dt; if (_hold * 1000.0f >= _cfg.holdMs) _done = true; }
  if (_phase == FAILED && _t * 1000.0f >= _cfg.failMs) _done = true;
}

void TuneView::draw(Canvas& c) {
  uint16_t* buf = c.getBuffer();
  const uint8_t* mbuf = _mask ? _mask->getBuffer() : nullptr;
  const int stride = (SW + 7) / 8;

  // Liquid surface per column. The wobble fades out when the glass is empty or full.
  int16_t ys[SW];
  const float base = SW - fillHeight(_level, _cfg.areaFill);
  float s = fminf(_level, 1.0f - _level) * 6.0f; if (s > 1) s = 1;
  const float a = _cfg.waveAmp * s, k = 2.0f * (float)M_PI / _cfg.waveLen;
  for (int x = 0; x < SW; x++)
    ys[x] = (int16_t)lroundf(base + a * sinf(k * x + _wave) + 0.5f * a * sinf(1.9f * k * x - 1.7f * _wave)
                             - s * _tilt * (x - VIS_SCREEN_R) / (float)VIS_SCREEN_R);   // turn right: right side rises
  if (_level <= 0.001f) for (int x = 0; x < SW; x++) ys[x] = SW + _cfg.surfaceH;   // empty: no surface line

  uint16_t* p = buf;
  for (int y = 0; y < SW; y++) {
    const uint8_t* mrow = mbuf ? mbuf + y * stride : nullptr;
    for (int x = 0; x < SW; x++, p++) {
      bool txt = mrow && (mrow[x >> 3] & (0x80 >> (x & 7)));
      int d = y - ys[x];
      if (d < 0)                   *p = txt ? _cfg.text : _cfg.bg;    // air
      else if (txt)                *p = _cfg.bg;                      // text cut out of the liquid
      else if (d < _cfg.surfaceH)  *p = _cfg.surface;
      else                         *p = _cfg.liquid;
    }
  }
}

}
#endif

//todo kata: fillHeight() runs a 20-step bisection every frame. Precompute a 64-entry table
//           level -> height once in begin() and interpolate. Check in the lab that the look is the same.
