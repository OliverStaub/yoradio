#include "visualconfig.h"
#if VISUAL_PLAYER
#include <atomic>
#include "Arduino.h"
#include "SPIFFS.h"
#include <Preferences.h>
#include "soc/gpio_reg.h"
#include "Tuner.h"
#include "ViewManager.h"
#include "AudioTap.h"
#include "../core/config.h"
#include "../core/player.h"
#include "../core/display.h"
#include "../core/network.h"
#include "../pluginsManager/pluginsManager.h"

#define TUNE_HAS_ENC (TUNE_ENC_CLK != 255 && TUNE_ENC_DT != 255)
#define TUNE_PREFS_NS "yovisual"           // own NVS namespace, separate from yoRadio's settings
#if TUNE_HAS_ENC
static_assert(TUNE_ENC_CLK < 32 && TUNE_ENC_DT < 32, "Tuner ISR reads GPIO_IN_REG: encoder pins must be < 32");
static_assert(TUNE_ENC_STEPS == 1 || TUNE_ENC_STEPS == 2 || TUNE_ENC_STEPS == 4, "TUNE_ENC_STEPS must be 1, 2 or 4");
#endif

namespace visual {

Tuner tuner;

/* ---------- player events (core 1) -> counters read on core 0 ---------- */
static std::atomic<uint32_t> s_starts{0};    // connected successfully
static std::atomic<uint32_t> s_changes{0};   // a play request finished (ok or failed)
class TunerHooks : public Plugin {
  public:
    void on_start_play() override     { s_starts.fetch_add(1); }
    void on_station_change() override { s_changes.fetch_add(1); }
    void attach() { registerPlugin(); }
};
static TunerHooks s_hooks;
uint32_t stationChanges() { return s_changes.load(); }

/* ---------- encoder ISR ---------- */
#if TUNE_HAS_ENC
// Quadrature decoding with a "back at the rest state" rule: a click only counts once the
// contacts are back in the detent, so contact bounce and half turns never count.
static DRAM_ATTR const int8_t QDEC[16] = { 0, -1, 1, 0, 1, 0, 0, -1, -1, 0, 0, 1, 0, 1, -1, 0 };
static volatile int32_t s_detents = 0;
static volatile int8_t  s_acc = 0;
static volatile uint8_t s_ab = 3, s_rest = 3;

static inline uint8_t IRAM_ATTR readAB() {     // register read: safe while flash cache is off
  uint32_t in = REG_READ(GPIO_IN_REG);
  return (uint8_t)((((in >> TUNE_ENC_CLK) & 1) << 1) | ((in >> TUNE_ENC_DT) & 1));
}
static void IRAM_ATTR encoderISR() {
  uint8_t ab = readAB();
  int8_t d = QDEC[(s_ab << 2) | ab];
  s_ab = ab;
  if (!d) return;
#if TUNE_ENC_STEPS == 1
  s_detents += d;
#else
  s_acc += d;
  bool rest = (ab == s_rest) || (TUNE_ENC_STEPS == 2 && ab == (s_rest ^ 3));
  if (rest) {
    if (s_acc >= TUNE_ENC_STEPS - 1) s_detents++;
    else if (s_acc <= -(TUNE_ENC_STEPS - 1)) s_detents--;
    s_acc = 0;
  }
#endif
}
#endif

/* ---------- setup ---------- */
void Tuner::_begin() {
  _begun = true;
#if TUNE_ENC_PWR != 255
  pinMode(TUNE_ENC_PWR, OUTPUT);             // the module's "+" (pull-ups) hangs on this pin
  digitalWrite(TUNE_ENC_PWR, HIGH);
  delay(2);                                  // let the lines settle before reading the rest state
#endif
#if TUNE_ENC_SW != 255
  pinMode(TUNE_ENC_SW, INPUT_PULLUP);
#endif
#if TUNE_HAS_ENC
  pinMode(TUNE_ENC_CLK, INPUT_PULLUP);
  pinMode(TUNE_ENC_DT, INPUT_PULLUP);
  s_rest = s_ab = readAB();                  // detent state (usually both high)
  attachInterrupt(digitalPinToInterrupt(TUNE_ENC_CLK), encoderISR, CHANGE);
  attachInterrupt(digitalPinToInterrupt(TUNE_ENC_DT), encoderISR, CHANGE);
  _lastDetents = s_detents;
  Serial.printf("[tune] knob on CLK=%d DT=%d SW=%d, rest state %d\n", TUNE_ENC_CLK, TUNE_ENC_DT, TUNE_ENC_SW, s_rest);
#endif
  // last chosen animation view (saved by _onPress), by name: survives reordering add() calls
  Preferences prefs;
  if (prefs.begin(TUNE_PREFS_NS, true)) {
    String v = prefs.getString("view", "");
    prefs.end();
    int idx = v.length() ? views.find(v.c_str()) : -1;
    if (idx > 0) views.show((uint8_t)idx);
  }
  s_hooks.attach();                           // here, not in a constructor: pm must exist first
  _seenStarts = s_starts.load();
  _seenChanges = s_changes.load();
}

/* ---------- station names (cached, no file access per click) ---------- */
void Tuner::_loadNames() {
  free(_names); _names = nullptr; _nameCount = 0;
  const uint16_t n = config.playlistLength();
  if (!n) return;
  File f = SPIFFS.open(PLAYLIST_PATH, "r");
  if (!f) return;
  _names = (char(*)[48])calloc(n, 48);
  if (!_names) { f.close(); return; }
  static char nm[BUFLEN], url[BUFLEN];
  int ovol;
  while (f.available() && _nameCount < n) {
    String line = f.readStringUntil('\n');
    if (config.parseCSV(line.c_str(), nm, url, ovol)) strlcpy(_names[_nameCount++], nm, 48);
  }
  f.close();
}

const char* Tuner::_name(uint16_t idx) {
  if (config.getMode() != PM_WEB) return config.stationByNum(idx);   // SD playlist: read on demand
  if (idx >= 1 && idx <= _nameCount) return _names[idx - 1];
  return "";
}

/* ---------- input ---------- */
void Tuner::_wake() {
  config.screensaverTicks = SCREENSAVERSTARTUPDELAY;
  config.screensaverPlayingTicks = SCREENSAVERSTARTUPDELAY;
  if (display.mode() != PLAYER) display.putRequest(NEWMODE, PLAYER);
}

void Tuner::_onTurn(int32_t delta, uint32_t now) {
  const uint16_t n = config.playlistLength();
  if (!n) return;
  if (n != _nameCount && config.getMode() == PM_WEB) _loadNames();  // playlist edited in the web UI
  if (_state == ST_IDLE || _pending == 0) _pending = config.lastStation();
#if TUNE_REVERSE
  delta = -delta;
#endif
  int32_t p = ((int32_t)_pending - 1 + delta) % n;
  if (p < 0) p += n;
  _pending = (uint16_t)(p + 1);
  _wake();
  const char* nm = _name(_pending);
  views.tune(nm, _pending, n, delta > 0 ? 1 : -1);
  _state = ST_BROWSING;
  _turnMs = now;
  Serial.printf("[tune] %+ld -> %u %s\n", (long)delta, _pending, nm);
}

void Tuner::_onPress() {
  if (display.mode() != PLAYER) { _wake(); return; }       // first press only wakes the screen
  _wake();
  if (views.tuning()) views.endTune();                     // skip the glass
  else {
    views.next();                                          // logs "[visual] view -> .."
    _saveMs = millis() + 3000;                             // save once you stop clicking: spares the flash
  }
}

/* ---------- main loop (display task, ~100 Hz) ---------- */
void Tuner::loop() {
  if (!_begun) _begin();                                    // also without a knob: hooks + saved view
#if TUNE_HAS_ENC || TUNE_ENC_SW != 255
  const uint32_t now = millis();
  const bool ready = (network.status == CONNECTED) && display.mode() != LOST && display.mode() != UPDATING;

  // 1. finished play requests (ours or not): keep the count of ours still in flight
  const uint32_t ch = s_changes.load();
  while (_seenChanges != ch) {
    _seenChanges++;
    const uint32_t st = s_starts.load();
    _lastOk = (st != _seenStarts);
    _seenStarts = st;
    if (_outstanding) _outstanding--;
  }

  // 2. knob
#if TUNE_HAS_ENC
  const int32_t det = s_detents;
  const int32_t delta = det - _lastDetents;
  _lastDetents = det;
  if (delta && ready) _onTurn(delta, now);
#endif
#if TUNE_ENC_SW != 255
  const bool raw = digitalRead(TUNE_ENC_SW) == LOW;
  if (raw != _btnRaw) { _btnRaw = raw; _btnMs = now; }
  else if (now - _btnMs >= 30 && raw != _btnDown) {        // 30 ms stable = debounced
    _btnDown = raw;
    if (raw && ready) _onPress();
  }
#endif

  // 3. remember the view (NVS write stalls flash access for a moment, so only once, after the clicking)
  if (_saveMs && (int32_t)(now - _saveMs) >= 0) {
    _saveMs = 0;
    Preferences prefs;
    if (prefs.begin(TUNE_PREFS_NS, false)) { prefs.putString("view", views.name(views.current())); prefs.end(); }
  }

  // 4. progress of the station we asked for
  switch (_state) {
    case ST_BROWSING:
      if (now - _turnMs < TUNE_SETTLE_MS) break;
      if (_pending != config.lastStation() || player.status() != PLAYING) {
        _outstanding++;
        player.sendCommand({PR_PLAY, (int)_pending});
        views.tunePhase(TuneView::CONNECTING);
        _state = ST_CONNECTING;
      } else {                                              // turned back to the station that plays
        views.tunePhase(TuneView::PLAYING);
        _state = ST_IDLE;
      }
      break;
    case ST_CONNECTING:
      if (_outstanding) break;                              // an older request may still be in flight
      if (_lastOk) {
        _head = tap::samplesWritten();
        _connMs = now;
        views.tunePhase(TuneView::CONNECTED);
        _state = ST_CONNECTED;
      } else {
        Serial.printf("[tune] %s failed\n", _name(_pending));
        views.tunePhase(TuneView::FAILED);
        _state = ST_IDLE;
      }
      break;
    case ST_CONNECTED:                                         // first decoded audio = it plays
      if (tap::samplesWritten() != _head || now - _connMs > 8000) {
        views.tunePhase(TuneView::PLAYING);
        _state = ST_IDLE;
      }
      break;
    default: break;
  }
#endif
}

}
#endif

//todo kata: a saved view name that no longer exists (e.g. after renaming a label) is ignored silently.
//           Print "[tune] saved view '<name>' not found" at boot so you notice.
