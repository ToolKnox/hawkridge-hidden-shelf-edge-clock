// Hidden Shelf Edge LED Clock - display, timekeeping and command logic.
// Firmware written by Hawkridge (MIT licence, see ../LICENSE).
//
// This header has no Arduino dependencies so the same code is compiled on the Nano and in the host unit tests
// (firmware/host-tests). Everything that touches hardware lives in hidden_shelf_clock.ino.
#pragma once

#include <stdint.h>
#include <string.h>

namespace shelfclock {

// ---- LED chain geometry ----------------------------------------------------------------------------------------
// The clock face is one chain of 23 strips with 9 LEDs each, wired from the electronics hub (top right) leftwards:
// strips 1-7 form the minute units digit, 8-14 the minute tens, 15-21 the hour units and 22-23 the hour tens "1".
const uint8_t kLedsPerStrip = 9;
const uint8_t kSlotsPerDigit = 7;
const uint8_t kLedsPerDigit = kLedsPerStrip * kSlotsPerDigit;  // 63
const uint8_t kFaceStrips = 23;
const uint16_t kFaceLeds = (uint16_t)kFaceStrips * kLedsPerStrip;  // 207
const uint8_t kDownLeds = 12;
const uint16_t kAllLeds = kFaceLeds + kDownLeds;  // 219

// Full digits by screen position, counted from the hub.
enum DigitPlace : uint8_t { PLACE_MIN_ONES = 0, PLACE_MIN_TENS = 1, PLACE_HOUR_ONES = 2 };

// The leading hour digit is only ever a "1": two vertical strips (upper and lower left) after the three full digits.
const uint16_t kHourTensFirstLed = 3 * kLedsPerDigit;  // 189
const uint8_t kHourTensLeds = 2 * kLedsPerStrip;       // 18

// Order of the seven strips inside one full digit (chain order).
enum Slot : uint8_t {
  SLOT_UPPER_RIGHT = 0,
  SLOT_TOP = 1,
  SLOT_UPPER_LEFT = 2,
  SLOT_MIDDLE = 3,
  SLOT_LOWER_RIGHT = 4,
  SLOT_BOTTOM = 5,
  SLOT_LOWER_LEFT = 6
};

inline uint8_t slotBit(Slot s) { return (uint8_t)(1u << s); }

// Which strips are lit for each numeral; bit n = Slot n.
inline uint8_t numeralMask(uint8_t numeral) {
  switch (numeral) {
    case 0: return slotBit(SLOT_UPPER_RIGHT) | slotBit(SLOT_TOP) | slotBit(SLOT_UPPER_LEFT) |
                   slotBit(SLOT_LOWER_RIGHT) | slotBit(SLOT_BOTTOM) | slotBit(SLOT_LOWER_LEFT);
    case 1: return slotBit(SLOT_UPPER_RIGHT) | slotBit(SLOT_LOWER_RIGHT);
    case 2: return slotBit(SLOT_UPPER_RIGHT) | slotBit(SLOT_TOP) | slotBit(SLOT_MIDDLE) | slotBit(SLOT_BOTTOM) |
                   slotBit(SLOT_LOWER_LEFT);
    case 3: return slotBit(SLOT_UPPER_RIGHT) | slotBit(SLOT_TOP) | slotBit(SLOT_MIDDLE) |
                   slotBit(SLOT_LOWER_RIGHT) | slotBit(SLOT_BOTTOM);
    case 4: return slotBit(SLOT_UPPER_RIGHT) | slotBit(SLOT_UPPER_LEFT) | slotBit(SLOT_MIDDLE) |
                   slotBit(SLOT_LOWER_RIGHT);
    case 5: return slotBit(SLOT_TOP) | slotBit(SLOT_UPPER_LEFT) | slotBit(SLOT_MIDDLE) | slotBit(SLOT_LOWER_RIGHT) |
                   slotBit(SLOT_BOTTOM);
    case 6: return slotBit(SLOT_TOP) | slotBit(SLOT_UPPER_LEFT) | slotBit(SLOT_MIDDLE) | slotBit(SLOT_LOWER_RIGHT) |
                   slotBit(SLOT_BOTTOM) | slotBit(SLOT_LOWER_LEFT);
    case 7: return slotBit(SLOT_UPPER_RIGHT) | slotBit(SLOT_TOP) | slotBit(SLOT_LOWER_RIGHT);
    case 8: return 0x7F;
    case 9: return slotBit(SLOT_UPPER_RIGHT) | slotBit(SLOT_TOP) | slotBit(SLOT_UPPER_LEFT) | slotBit(SLOT_MIDDLE) |
                   slotBit(SLOT_LOWER_RIGHT);
    default: return 0;
  }
}

// First LED index of one strip of a full digit.
inline uint16_t stripStart(DigitPlace place, Slot slot) {
  return (uint16_t)place * kLedsPerDigit + (uint16_t)slot * kLedsPerStrip;
}

// ---- Hours -----------------------------------------------------------------------------------------------------
// 24-hour clock value (0-23) to the number shown on the 12-hour face.
inline uint8_t hourOnFace(uint8_t hour24, bool midnightShowsZero) {
  uint8_t h = hour24 % 12;
  if (h != 0) return h;
  if (hour24 == 0 && midnightShowsZero) return 0;
  return 12;
}

// ---- Drawing ---------------------------------------------------------------------------------------------------
inline uint16_t channelSum(uint32_t rgb) {
  return (uint16_t)(((rgb >> 16) & 0xFF) + ((rgb >> 8) & 0xFF) + (rgb & 0xFF));
}

struct FaceState {
  bool timeKnown;   // false: show the "no time" bars instead of digits
  uint8_t hour24;   // 0-23
  uint8_t minute;   // 0-59
  bool barsOn;      // blink phase for the "no time" bars
};

// Writes every face LED through sink.set(index, rgb) and returns the sum of R+G+B over all LEDs (used for the
// current estimate). Sink is any object with a set(uint16_t, uint32_t) member.
template <class Sink>
uint32_t drawFace(Sink& sink, const FaceState& st, uint32_t minuteColour, uint32_t hourColour,
                  bool midnightShowsZero) {
  uint32_t total = 0;
  uint8_t masks[3];
  bool hourTensLit = false;
  if (st.timeKnown) {
    uint8_t shown = hourOnFace(st.hour24, midnightShowsZero);
    masks[PLACE_MIN_ONES] = numeralMask(st.minute % 10);
    masks[PLACE_MIN_TENS] = numeralMask((st.minute / 10) % 10);
    masks[PLACE_HOUR_ONES] = numeralMask(shown % 10);
    hourTensLit = shown >= 10;
  } else {
    uint8_t bar = st.barsOn ? slotBit(SLOT_MIDDLE) : 0;
    masks[0] = masks[1] = masks[2] = bar;
  }
  for (uint8_t place = 0; place < 3; place++) {
    uint32_t colour = (place == PLACE_HOUR_ONES) ? hourColour : minuteColour;
    for (uint8_t slot = 0; slot < kSlotsPerDigit; slot++) {
      bool lit = (masks[place] >> slot) & 1;
      uint16_t first = stripStart((DigitPlace)place, (Slot)slot);
      for (uint8_t i = 0; i < kLedsPerStrip; i++) {
        sink.set(first + i, lit ? colour : 0);
        if (lit) total += channelSum(colour);
      }
    }
  }
  for (uint8_t i = 0; i < kHourTensLeds; i++) {
    sink.set(kHourTensFirstLed + i, hourTensLit ? hourColour : 0);
    if (hourTensLit) total += channelSum(hourColour);
  }
  return total;
}

// Sink that only counts; used to get the channel sum before the brightness is chosen.
struct CountingSink {
  void set(uint16_t, uint32_t) {}
};

// ---- Light sensor ----------------------------------------------------------------------------------------------
const uint8_t kMaxFaceBrightness = 200;
const uint8_t kMinFaceBrightness = 1;
const uint16_t kLightBright = 50;   // reading in a bright room -> full face brightness
const uint16_t kLightDark = 1000;   // reading in a dark room -> lowest face brightness

// Averaged A0 reading (0-1023) to face brightness, always within 1..200.
inline uint8_t brightnessForLight(uint16_t reading) {
  if (reading <= kLightBright) return kMaxFaceBrightness;
  if (reading >= kLightDark) return kMinFaceBrightness;
  uint32_t span = kLightDark - kLightBright;                               // 950
  uint32_t drop = (uint32_t)(reading - kLightBright) * (kMaxFaceBrightness - kMinFaceBrightness);
  uint32_t value = kMaxFaceBrightness - (drop + span / 2) / span;
  if (value < kMinFaceBrightness) value = kMinFaceBrightness;
  if (value > kMaxFaceBrightness) value = kMaxFaceBrightness;
  return (uint8_t)value;
}

// Mean of the most recent 12 readings (fewer right after start-up).
class LightAverage {
 public:
  static const uint8_t kSize = 12;
  LightAverage() : next_(0), filled_(0), sum_(0) { memset(buf_, 0, sizeof(buf_)); }
  void add(uint16_t reading) {
    if (filled_ == kSize) sum_ -= buf_[next_];
    else filled_++;
    buf_[next_] = reading;
    sum_ += reading;
    next_ = (uint8_t)((next_ + 1) % kSize);
  }
  uint8_t count() const { return filled_; }
  uint16_t mean() const {
    if (filled_ == 0) return 0;
    return (uint16_t)((sum_ + filled_ / 2) / filled_);
  }

 private:
  uint16_t buf_[kSize];
  uint8_t next_;
  uint8_t filled_;
  uint32_t sum_;
};

// Moves current towards target by at most maxStep (smooth dimming without visible jumps).
inline uint8_t stepTowards(uint8_t current, uint8_t target, uint8_t maxStep) {
  if (current < target) return (uint8_t)((target - current > maxStep) ? current + maxStep : target);
  if (current > target) return (uint8_t)((current - target > maxStep) ? current - maxStep : target);
  return current;
}

// ---- Current estimate and cap ----------------------------------------------------------------------------------
// One WS2812B channel at full value draws about 20 mA; every LED draws about 1 mA even when dark.
const uint16_t kMilliampsPerChannel = 20;
const uint16_t kIdleMilliampsPerLed = 1;

// mA for a set of LEDs whose R+G+B sum is channelTotal, shown at brightness 0-255 (rounded up).
inline uint32_t colourMilliamps(uint32_t channelTotal, uint8_t brightness) {
  // Largest case: all 219 LEDs white = 167535 x 255 x 20 = 854 million, well inside 32 bits.
  uint32_t num = channelTotal * brightness * kMilliampsPerChannel;
  return (num + 65024u) / 65025u;
}

inline uint32_t estimateMilliamps(uint32_t faceTotal, uint8_t faceBrightness, uint32_t downTotal,
                                  uint8_t downBrightness) {
  return colourMilliamps(faceTotal, faceBrightness) + colourMilliamps(downTotal, downBrightness) +
         (uint32_t)kAllLeds * kIdleMilliampsPerLed;
}

// Highest face brightness <= wanted that keeps the estimate within limitMa (never below 1).
inline uint8_t capFaceBrightness(uint32_t faceTotal, uint8_t wanted, uint32_t downTotal, uint8_t downBrightness,
                                 uint32_t limitMa) {
  uint8_t b = wanted;
  while (b > 1 && estimateMilliamps(faceTotal, b, downTotal, downBrightness) > limitMa) b--;
  return b;
}

// ---- Segment test sequence -------------------------------------------------------------------------------------
// TEST lights the 23 face strips one after another in chain order, then the 12 downlights one at a time.
const uint8_t kTestSteps = kFaceStrips + kDownLeds;  // 35
const uint16_t kTestStepMs = 300;
const uint8_t kTestBrightness = 40;

struct TestLight {
  bool onFace;     // true: face chain, false: downlight chain
  uint16_t first;  // first LED index in that chain
  uint8_t count;   // number of LEDs lit
};

inline TestLight testLight(uint8_t step) {
  TestLight t;
  if (step < kFaceStrips) {
    t.onFace = true;
    t.first = (uint16_t)step * kLedsPerStrip;
    t.count = kLedsPerStrip;
  } else {
    t.onFace = false;
    t.first = (uint16_t)(step - kFaceStrips);
    t.count = 1;
  }
  return t;
}

// ---- Calendar and DS3231 registers -----------------------------------------------------------------------------
struct DateTime {
  uint16_t year;  // 2000-2099
  uint8_t month;  // 1-12
  uint8_t day;    // 1-31
  uint8_t hour;   // 0-23
  uint8_t minute;
  uint8_t second;
};

inline bool isLeapYear(uint16_t y) { return (y % 4 == 0 && y % 100 != 0) || (y % 400 == 0); }

inline uint8_t monthLength(uint16_t year, uint8_t month) {
  static const uint8_t lengths[12] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
  if (month < 1 || month > 12) return 0;
  if (month == 2 && isLeapYear(year)) return 29;
  return lengths[month - 1];
}

inline bool isValidDateTime(const DateTime& t) {
  if (t.year < 2000 || t.year > 2099) return false;
  if (t.month < 1 || t.month > 12) return false;
  if (t.day < 1 || t.day > monthLength(t.year, t.month)) return false;
  return t.hour <= 23 && t.minute <= 59 && t.second <= 59;
}

// ISO weekday, 1 = Monday ... 7 = Sunday (stored in the DS3231 day register, which the clock itself ignores).
inline uint8_t isoWeekday(uint16_t year, uint8_t month, uint8_t day) {
  // Days since 2000-01-01 (a Saturday).
  uint32_t days = 0;
  for (uint16_t y = 2000; y < year; y++) days += isLeapYear(y) ? 366 : 365;
  for (uint8_t m = 1; m < month; m++) days += monthLength(year, m);
  days += day - 1;
  return (uint8_t)(((days + 5) % 7) + 1);  // 2000-01-01 -> 6 (Saturday)
}

inline uint8_t toBcd(uint8_t v) { return (uint8_t)(((v / 10) << 4) | (v % 10)); }
inline uint8_t fromBcd(uint8_t v) { return (uint8_t)((v >> 4) * 10 + (v & 0x0F)); }
inline bool isBcd(uint8_t v) { return (v & 0x0F) <= 9 && (v >> 4) <= 9; }

const uint8_t kRtcAddress = 0x68;
const uint8_t kRtcTimeRegs = 7;          // registers 0x00-0x06
const uint8_t kRtcControlReg = 0x0E;
const uint8_t kRtcStatusReg = 0x0F;
const uint8_t kRtcOscStoppedBit = 0x80;  // status register: oscillator stopped (time not trustworthy)
const uint8_t kRtcOscDisableBit = 0x80;  // control register: oscillator off on battery when set

// DS3231 registers 0x00-0x06 (seconds .. year), 24-hour mode, years 2000-2099.
inline void encodeRtc(const DateTime& t, uint8_t regs[kRtcTimeRegs]) {
  regs[0] = toBcd(t.second);
  regs[1] = toBcd(t.minute);
  regs[2] = toBcd(t.hour);  // bit 6 clear = 24-hour mode
  regs[3] = isoWeekday(t.year, t.month, t.day);
  regs[4] = toBcd(t.day);
  regs[5] = toBcd(t.month);  // bit 7 (century) clear
  regs[6] = toBcd((uint8_t)(t.year - 2000));
}

// Reads registers 0x00-0x06 back into a DateTime. Accepts the chip's 12-hour mode too. Returns false for values
// that cannot be a real time (e.g. a module that is not a DS3231, or garbage after a power fault).
inline bool decodeRtc(const uint8_t regs[kRtcTimeRegs], DateTime& t) {
  uint8_t sec = regs[0] & 0x7F, min = regs[1] & 0x7F, hr = regs[2], day = regs[4] & 0x3F,
          mon = regs[5] & 0x1F, yr = regs[6];
  if (!isBcd(sec) || !isBcd(min) || !isBcd(day) || !isBcd(mon) || !isBcd(yr)) return false;
  uint8_t hour;
  if (hr & 0x40) {  // 12-hour mode: bit 5 = PM, bits 4-0 = 1-12
    uint8_t h12 = hr & 0x1F;
    if (!isBcd(h12)) return false;
    h12 = fromBcd(h12);
    if (h12 < 1 || h12 > 12) return false;
    hour = (uint8_t)((h12 % 12) + ((hr & 0x20) ? 12 : 0));
  } else {
    uint8_t h24 = hr & 0x3F;
    if (!isBcd(h24)) return false;
    hour = fromBcd(h24);
  }
  t.second = fromBcd(sec);
  t.minute = fromBcd(min);
  t.hour = hour;
  t.day = fromBcd(day);
  t.month = fromBcd(mon);
  t.year = (uint16_t)(2000 + fromBcd(yr));
  return isValidDateTime(t);
}

// ---- Serial commands -------------------------------------------------------------------------------------------
enum CommandKind : uint8_t {
  CMD_EMPTY,     // blank line: ignored
  CMD_SET_TIME,  // T YYYY-MM-DD HH:MM:SS
  CMD_BAD_TIME,  // starts with T but the date/time is malformed or out of range
  CMD_STATUS,    // S
  CMD_TEST,      // TEST
  CMD_HELP,      // ?
  CMD_UNKNOWN
};

struct Command {
  CommandKind kind;
  DateTime time;  // valid only for CMD_SET_TIME
};

namespace detail {
inline char upper(char c) { return (c >= 'a' && c <= 'z') ? (char)(c - 'a' + 'A') : c; }
inline bool isSpace(char c) { return c == ' ' || c == '\t'; }
inline bool isDigit(char c) { return c >= '0' && c <= '9'; }

// Reads exactly n digits at p; advances p.
inline bool digits(const char*& p, uint8_t n, uint16_t& out) {
  out = 0;
  for (uint8_t i = 0; i < n; i++) {
    if (!isDigit(p[i])) return false;
    out = (uint16_t)(out * 10 + (p[i] - '0'));
  }
  p += n;
  return true;
}

inline bool expect(const char*& p, char c) {
  if (*p != c) return false;
  p++;
  return true;
}

// Compares the whole token [p, end) case-insensitively with word.
inline bool sameWord(const char* p, const char* end, const char* word) {
  size_t len = (size_t)(end - p);
  if (strlen(word) != len) return false;
  for (size_t i = 0; i < len; i++)
    if (upper(p[i]) != word[i]) return false;
  return true;
}
}  // namespace detail

inline Command parseCommand(const char* line) {
  Command cmd;
  cmd.kind = CMD_UNKNOWN;
  memset(&cmd.time, 0, sizeof(cmd.time));
  const char* p = line;
  while (detail::isSpace(*p)) p++;
  const char* end = p + strlen(p);
  while (end > p && detail::isSpace(end[-1])) end--;
  if (p == end) {
    cmd.kind = CMD_EMPTY;
    return cmd;
  }
  if (detail::sameWord(p, end, "TEST")) cmd.kind = CMD_TEST;
  else if (detail::sameWord(p, end, "S")) cmd.kind = CMD_STATUS;
  else if (detail::sameWord(p, end, "?")) cmd.kind = CMD_HELP;
  else if (detail::upper(*p) == 'T' && (p + 1 == end || detail::isSpace(p[1]))) {
    cmd.kind = CMD_BAD_TIME;
    const char* q = p + 1;
    while (q < end && detail::isSpace(*q)) q++;
    uint16_t y, mo, d, h, mi, s;
    if (!detail::digits(q, 4, y) || !detail::expect(q, '-') || !detail::digits(q, 2, mo) ||
        !detail::expect(q, '-') || !detail::digits(q, 2, d))
      return cmd;
    if (q >= end || !detail::isSpace(*q)) return cmd;
    while (q < end && detail::isSpace(*q)) q++;
    if (!detail::digits(q, 2, h) || !detail::expect(q, ':') || !detail::digits(q, 2, mi) ||
        !detail::expect(q, ':') || !detail::digits(q, 2, s))
      return cmd;
    if (q != end) return cmd;
    DateTime t;
    t.year = y;
    t.month = (uint8_t)mo;
    t.day = (uint8_t)d;
    t.hour = (uint8_t)h;
    t.minute = (uint8_t)mi;
    t.second = (uint8_t)s;
    if (!isValidDateTime(t)) return cmd;
    cmd.kind = CMD_SET_TIME;
    cmd.time = t;
  }
  return cmd;
}

// Collects serial characters into lines of at most kMaxLine characters.
class LineCollector {
 public:
  static const uint8_t kMaxLine = 32;
  enum Result : uint8_t { PENDING, LINE, TOO_LONG };

  LineCollector() : len_(0), overflow_(false) { buf_[0] = 0; }

  // Feed one character. LINE: line() holds the finished line. TOO_LONG: the line was discarded.
  Result feed(char c) {
    if (c == '\r' || c == '\n') {
      Result r = overflow_ ? TOO_LONG : LINE;
      buf_[len_] = 0;
      if (overflow_) buf_[0] = 0;
      len_ = 0;
      overflow_ = false;
      return r;
    }
    if (len_ < kMaxLine) buf_[len_++] = c;
    else overflow_ = true;
    return PENDING;
  }
  // Ends a line that never got a line ending (Serial Monitor set to "No line ending"). The sketch calls it after a
  // quiet gap, so an unfinished line cannot hold the LED updates forever. PENDING when nothing is waiting.
  Result finish() {
    if (!midLine()) return PENDING;
    return feed('\n');
  }
  const char* line() const { return buf_; }
  bool midLine() const { return len_ > 0 || overflow_; }

 private:
  char buf_[kMaxLine + 1];
  uint8_t len_;
  bool overflow_;
};

}  // namespace shelfclock
