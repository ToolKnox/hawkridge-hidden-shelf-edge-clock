// Host unit tests for the Hidden Shelf Edge Clock logic (no hardware needed).
// Run: make -C firmware/host-tests
#include <stdio.h>
#include <stdlib.h>

#include "clock_logic.h"

using namespace shelfclock;

static int failures = 0;
static int checks = 0;

#define CHECK(cond)                                                    \
  do {                                                                 \
    checks++;                                                          \
    if (!(cond)) {                                                     \
      failures++;                                                      \
      printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond);           \
    }                                                                  \
  } while (0)

#define CHECK_EQ(a, b)                                                                      \
  do {                                                                                      \
    checks++;                                                                               \
    long _a = (long)(a), _b = (long)(b);                                                    \
    if (_a != _b) {                                                                         \
      failures++;                                                                           \
      printf("FAIL %s:%d: %s == %s (%ld != %ld)\n", __FILE__, __LINE__, #a, #b, _a, _b);   \
    }                                                                                       \
  } while (0)

struct ArraySink {
  uint32_t px[kFaceLeds];
  int writes[kFaceLeds];
  ArraySink() {
    for (int i = 0; i < kFaceLeds; i++) {
      px[i] = 0xDEADBEEF;
      writes[i] = 0;
    }
  }
  void set(uint16_t i, uint32_t rgb) {
    if (i >= kFaceLeds) {
      printf("FAIL out-of-range index %u\n", i);
      failures++;
      return;
    }
    px[i] = rgb;
    writes[i]++;
  }
  int litCount() const {
    int n = 0;
    for (int i = 0; i < kFaceLeds; i++) n += px[i] != 0;
    return n;
  }
};

static uint8_t maskFromSlots(const int* slots, int n) {
  uint8_t m = 0;
  for (int i = 0; i < n; i++) m |= (uint8_t)(1u << slots[i]);
  return m;
}

// Spec table (docs/firmware-spec.md "Digit patterns").
static void testNumerals() {
  const int d0[] = {0, 1, 2, 4, 5, 6}, d1[] = {0, 4}, d2[] = {0, 1, 3, 5, 6}, d3[] = {0, 1, 3, 4, 5},
            d4[] = {0, 2, 3, 4}, d5[] = {1, 2, 3, 4, 5}, d6[] = {1, 2, 3, 4, 5, 6}, d7[] = {0, 1, 4},
            d8[] = {0, 1, 2, 3, 4, 5, 6}, d9[] = {0, 1, 2, 3, 4};
  CHECK_EQ(numeralMask(0), maskFromSlots(d0, 6));
  CHECK_EQ(numeralMask(1), maskFromSlots(d1, 2));
  CHECK_EQ(numeralMask(2), maskFromSlots(d2, 5));
  CHECK_EQ(numeralMask(3), maskFromSlots(d3, 5));
  CHECK_EQ(numeralMask(4), maskFromSlots(d4, 4));
  CHECK_EQ(numeralMask(5), maskFromSlots(d5, 5));
  CHECK_EQ(numeralMask(6), maskFromSlots(d6, 6));
  CHECK_EQ(numeralMask(7), maskFromSlots(d7, 3));
  CHECK_EQ(numeralMask(8), maskFromSlots(d8, 7));
  CHECK_EQ(numeralMask(9), maskFromSlots(d9, 5));
  CHECK_EQ(numeralMask(10), 0);
  // 9 has no bottom bar, 6 no upper right.
  CHECK(!(numeralMask(9) & slotBit(SLOT_BOTTOM)));
  CHECK(!(numeralMask(6) & slotBit(SLOT_UPPER_RIGHT)));
}

// Spec "LED layout": 0-62 minute ones, 63-125 minute tens, 126-188 hour ones, 189-206 hour tens.
static void testLedRanges() {
  CHECK_EQ(kFaceLeds, 207);
  CHECK_EQ(kDownLeds, 12);
  CHECK_EQ(stripStart(PLACE_MIN_ONES, SLOT_UPPER_RIGHT), 0);
  CHECK_EQ(stripStart(PLACE_MIN_ONES, SLOT_LOWER_LEFT) + 8, 62);
  CHECK_EQ(stripStart(PLACE_MIN_TENS, SLOT_UPPER_RIGHT), 63);
  CHECK_EQ(stripStart(PLACE_MIN_TENS, SLOT_LOWER_LEFT) + 8, 125);
  CHECK_EQ(stripStart(PLACE_HOUR_ONES, SLOT_UPPER_RIGHT), 126);
  CHECK_EQ(stripStart(PLACE_HOUR_ONES, SLOT_LOWER_LEFT) + 8, 188);
  CHECK_EQ(kHourTensFirstLed, 189);
  CHECK_EQ(kHourTensFirstLed + kHourTensLeds - 1, 206);
  // Each slot of each digit is strip (place*7 + slot + 1) in the wiring diagram numbering.
  for (int place = 0; place < 3; place++)
    for (int slot = 0; slot < 7; slot++)
      CHECK_EQ(stripStart((DigitPlace)place, (Slot)slot), (place * 7 + slot) * 9);
  // drawFace writes every face LED exactly once.
  ArraySink s;
  FaceState st = {true, 13, 47, false};
  drawFace(s, st, 0x800000, 0x008000, false);
  for (int i = 0; i < kFaceLeds; i++) CHECK_EQ(s.writes[i], 1);
}

static void testHours() {
  const uint8_t want12[24] = {12, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11};
  for (int h = 0; h < 24; h++) {
    CHECK_EQ(hourOnFace((uint8_t)h, false), want12[h]);
    CHECK_EQ(hourOnFace((uint8_t)h, true), h == 0 ? 0 : want12[h]);
  }
}

static bool rangeIs(const ArraySink& s, int first, int count, uint32_t colour) {
  for (int i = first; i < first + count; i++)
    if (s.px[i] != colour) return false;
  return true;
}

static void testDrawing() {
  const uint32_t R = 0x800000, G = 0x008000;
  // 10:08 (the spec's worst case): every strip of minute ones (8), minute tens 0, hour ones 0, hour tens on.
  {
    ArraySink s;
    FaceState st = {true, 22, 8, false};
    uint32_t total = drawFace(s, st, R, G, false);
    CHECK(rangeIs(s, 0, 63, R));  // 8
    for (int slot = 0; slot < 7; slot++)
      CHECK(rangeIs(s, 63 + slot * 9, 9, slot == SLOT_MIDDLE ? 0 : R));  // 0
    for (int slot = 0; slot < 7; slot++)
      CHECK(rangeIs(s, 126 + slot * 9, 9, slot == SLOT_MIDDLE ? 0 : G));  // 0
    CHECK(rangeIs(s, 189, 18, G));  // leading 1
    CHECK_EQ(s.litCount(), 63 + 54 + 54 + 18);
    CHECK_EQ(total, (uint32_t)189 * 128);
  }
  // 9:05: no leading zero, hour tens dark.
  {
    ArraySink s;
    FaceState st = {true, 9, 5, false};
    drawFace(s, st, R, G, false);
    CHECK(rangeIs(s, 189, 18, 0));
    CHECK(rangeIs(s, 63 + SLOT_BOTTOM * 9, 9, R));  // minute tens 0 shown
    CHECK(rangeIs(s, 126 + SLOT_BOTTOM * 9, 9, 0));  // 9 has no bottom bar
  }
  // 12:00 noon and midnight options.
  {
    ArraySink a, b;
    FaceState mid = {true, 0, 0, false};
    drawFace(a, mid, R, G, false);
    CHECK(rangeIs(a, 189, 18, G));                             // "12"
    CHECK(rangeIs(a, 126 + SLOT_TOP * 9, 9, G));              // 2 has top
    drawFace(b, mid, R, G, true);
    CHECK(rangeIs(b, 189, 18, 0));                             // "0"
    CHECK(rangeIs(b, 126 + SLOT_LOWER_RIGHT * 9, 9, G));      // 0 has lower right
  }
  // No time: dim middle bars on the three full digits, blinking; nothing else lit.
  {
    ArraySink on, off;
    FaceState a = {false, 0, 0, true}, b = {false, 0, 0, false};
    uint32_t t1 = drawFace(on, a, R, G, false);
    uint32_t t2 = drawFace(off, b, R, G, false);
    CHECK_EQ(on.litCount(), 27);
    CHECK(rangeIs(on, 0 + SLOT_MIDDLE * 9, 9, R));
    CHECK(rangeIs(on, 63 + SLOT_MIDDLE * 9, 9, R));
    CHECK(rangeIs(on, 126 + SLOT_MIDDLE * 9, 9, G));
    CHECK(rangeIs(on, 189, 18, 0));
    CHECK_EQ(off.litCount(), 0);
    CHECK_EQ(t2, 0);
    CHECK_EQ(t1, 27 * 128);
  }
  // Every hour/minute combination draws a known pattern with only the two colours.
  for (int h = 0; h < 24; h++)
    for (int m = 0; m < 60; m++) {
      ArraySink s;
      FaceState st = {true, (uint8_t)h, (uint8_t)m, false};
      drawFace(s, st, R, G, false);
      for (int i = 0; i < 126; i++) CHECK(s.px[i] == 0 || s.px[i] == R);
      for (int i = 126; i < 207; i++) CHECK(s.px[i] == 0 || s.px[i] == G);
    }
}

static void testBrightness() {
  CHECK_EQ(brightnessForLight(0), 200);
  CHECK_EQ(brightnessForLight(50), 200);
  CHECK_EQ(brightnessForLight(525), 100);
  CHECK_EQ(brightnessForLight(1000), 1);
  CHECK_EQ(brightnessForLight(1023), 1);  // the original code wrapped here; must stay at the minimum
  uint8_t prev = 255;
  for (int r = 0; r <= 1023; r++) {
    uint8_t b = brightnessForLight((uint16_t)r);
    CHECK(b >= 1 && b <= 200);
    CHECK(b <= prev);
    prev = b;
  }
  CHECK_EQ(stepTowards(200, 1, 6), 194);
  CHECK_EQ(stepTowards(4, 1, 6), 1);
  CHECK_EQ(stepTowards(10, 100, 6), 16);
  CHECK_EQ(stepTowards(98, 100, 6), 100);
  CHECK_EQ(stepTowards(50, 50, 6), 50);
}

static void testAverage() {
  LightAverage avg;
  CHECK_EQ(avg.count(), 0);
  CHECK_EQ(avg.mean(), 0);
  avg.add(100);
  CHECK_EQ(avg.mean(), 100);
  avg.add(200);
  CHECK_EQ(avg.mean(), 150);
  for (int i = 0; i < 10; i++) avg.add(300);
  CHECK_EQ(avg.count(), 12);
  CHECK_EQ(avg.mean(), (100 + 200 + 3000 + 6) / 12);  // rounded mean 275
  for (int i = 0; i < 12; i++) avg.add(1023);
  CHECK_EQ(avg.mean(), 1023);
  avg.add(0);  // oldest 1023 drops out
  CHECK_EQ(avg.mean(), (11 * 1023 + 6) / 12);
  CHECK_EQ(avg.count(), 12);
}

static void testPower() {
  const uint32_t white = channelSum(0xFFFFFF);
  const uint32_t downTotal = 12 * white;
  CHECK_EQ(white, 765);
  CHECK_EQ(colourMilliamps(0, 200), 0);
  CHECK_EQ(colourMilliamps(765, 255), 60);  // one white LED at full: 3 x 20 mA
  CHECK_EQ(estimateMilliamps(0, 0, 0, 0), 219);  // idle current of all LEDs
  // All-white face at full sensor brightness must be scaled to <= 3000 mA.
  uint32_t faceWhite = (uint32_t)kFaceLeds * white;
  uint32_t uncapped = estimateMilliamps(faceWhite, 200, downTotal, 50);
  CHECK(uncapped > 3000);
  uint8_t b = capFaceBrightness(faceWhite, 200, downTotal, 50, 3000);
  CHECK(b < 200 && b >= 1);
  CHECK(estimateMilliamps(faceWhite, b, downTotal, 50) <= 3000);
  CHECK(estimateMilliamps(faceWhite, (uint8_t)(b + 1), downTotal, 50) > 3000);  // highest that fits
  printf("  all-white face: uncapped %lu mA, capped brightness %u -> %lu mA\n", (unsigned long)uncapped, b,
         (unsigned long)estimateMilliamps(faceWhite, b, downTotal, 50));
  // Defaults (red/green 0x80) at 10:08 stay well under the limit, no scaling.
  ArraySink s;
  FaceState st = {true, 10, 8, false};
  uint32_t faceTotal = drawFace(s, st, 0x800000, 0x008000, false);
  uint32_t def = estimateMilliamps(faceTotal, 200, downTotal, 50);
  CHECK(def < 2000 && def > 1500);
  CHECK_EQ(capFaceBrightness(faceTotal, 200, downTotal, 50, 3000), 200);
  printf("  defaults at 10:08: %lu mA\n", (unsigned long)def);
  // Impossible limit never goes below 1.
  CHECK_EQ(capFaceBrightness(faceWhite, 200, downTotal, 50, 10), 1);
}

static void testSequence() {
  CHECK_EQ(kTestSteps, 35);
  for (int i = 0; i < 23; i++) {
    TestLight t = testLight((uint8_t)i);
    CHECK(t.onFace);
    CHECK_EQ(t.first, i * 9);
    CHECK_EQ(t.count, 9);
  }
  for (int i = 0; i < 12; i++) {
    TestLight t = testLight((uint8_t)(23 + i));
    CHECK(!t.onFace);
    CHECK_EQ(t.first, i);
    CHECK_EQ(t.count, 1);
  }
  CHECK_EQ(kTestStepMs, 300);
  CHECK_EQ(kTestBrightness, 40);
}

static bool sameTime(const DateTime& a, const DateTime& b) {
  return a.year == b.year && a.month == b.month && a.day == b.day && a.hour == b.hour && a.minute == b.minute &&
         a.second == b.second;
}

static void testCalendarAndRtc() {
  CHECK(isLeapYear(2000));
  CHECK(!isLeapYear(2100));
  CHECK(isLeapYear(2028));
  CHECK(!isLeapYear(2026));
  CHECK_EQ(monthLength(2026, 2), 28);
  CHECK_EQ(monthLength(2028, 2), 29);
  CHECK_EQ(monthLength(2026, 4), 30);
  CHECK_EQ(isoWeekday(2000, 1, 1), 6);    // Saturday
  CHECK_EQ(isoWeekday(2026, 12, 20), 7);  // Sunday
  CHECK_EQ(isoWeekday(2027, 1, 1), 5);    // Friday
  CHECK_EQ(toBcd(59), 0x59);
  CHECK_EQ(fromBcd(0x47), 47);
  // Round trip through the registers for a spread of times.
  for (int y = 2000; y <= 2099; y += 7)
    for (int mo = 1; mo <= 12; mo++) {
      DateTime t = {(uint16_t)y, (uint8_t)mo, monthLength((uint16_t)y, (uint8_t)mo), (uint8_t)((y + mo) % 24),
                    (uint8_t)((y * mo) % 60), (uint8_t)((y + 3 * mo) % 60)};
      uint8_t regs[7];
      encodeRtc(t, regs);
      CHECK(!(regs[2] & 0x40));  // 24-hour mode
      CHECK(!(regs[5] & 0x80));  // century bit clear
      DateTime back;
      CHECK(decodeRtc(regs, back));
      CHECK(sameTime(t, back));
    }
  // 12-hour mode written by another tool: 11 PM -> 23, 12 AM -> 0, 12 PM -> 12.
  uint8_t r12[7] = {0x00, 0x30, (uint8_t)(0x40 | 0x20 | 0x11), 1, 0x20, 0x12, 0x26};
  DateTime t;
  CHECK(decodeRtc(r12, t));
  CHECK_EQ(t.hour, 23);
  r12[2] = 0x40 | 0x12;
  CHECK(decodeRtc(r12, t));
  CHECK_EQ(t.hour, 0);
  r12[2] = 0x40 | 0x20 | 0x12;
  CHECK(decodeRtc(r12, t));
  CHECK_EQ(t.hour, 12);
  // Garbage is rejected (all 0xFF = no chip answering properly, impossible date).
  uint8_t junk[7] = {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF};
  CHECK(!decodeRtc(junk, t));
  uint8_t feb30[7] = {0, 0, 0x12, 1, 0x30, 0x02, 0x26};
  CHECK(!decodeRtc(feb30, t));
  uint8_t hour25[7] = {0, 0, 0x25, 1, 0x01, 0x01, 0x26};
  CHECK(!decodeRtc(hour25, t));
}

static void testParser() {
  Command c = parseCommand("T 2026-12-20 14:30:00");
  CHECK_EQ(c.kind, CMD_SET_TIME);
  CHECK_EQ(c.time.year, 2026);
  CHECK_EQ(c.time.month, 12);
  CHECK_EQ(c.time.day, 20);
  CHECK_EQ(c.time.hour, 14);
  CHECK_EQ(c.time.minute, 30);
  CHECK_EQ(c.time.second, 0);
  CHECK_EQ(parseCommand("t 2028-02-29 23:59:59").kind, CMD_SET_TIME);  // leap day, lower case
  CHECK_EQ(parseCommand("  T   2000-01-01   00:00:00  ").kind, CMD_SET_TIME);
  CHECK_EQ(parseCommand("T 2099-12-31 23:59:59").kind, CMD_SET_TIME);
  const char* bad[] = {"T",
                       "T 2026-02-29 12:00:00",  // not a leap year
                       "T 2026-04-31 12:00:00",  "T 2026-13-01 12:00:00", "T 2026-00-10 12:00:00",
                       "T 2026-12-00 12:00:00",  "T 1999-12-31 23:59:59", "T 2100-01-01 00:00:00",
                       "T 2026-12-20 24:00:00",  "T 2026-12-20 12:60:00", "T 2026-12-20 12:00:60",
                       "T 2026-12-20",           "T 26-12-20 12:00:00",   "T 2026-12-20 12:00",
                       "T 2026/12/20 12:00:00",  "T 2026-12-20T12:00:00", "T 2026-12-20 12:00:00x",
                       "T 2026-1-20 12:00:00",   "T 2026-12-20 1:00:00"};
  for (unsigned i = 0; i < sizeof(bad) / sizeof(bad[0]); i++) {
    Command b = parseCommand(bad[i]);
    if (b.kind != CMD_BAD_TIME) printf("  unexpected kind %d for '%s'\n", b.kind, bad[i]);
    CHECK_EQ(b.kind, CMD_BAD_TIME);
  }
  CHECK_EQ(parseCommand("S").kind, CMD_STATUS);
  CHECK_EQ(parseCommand(" s ").kind, CMD_STATUS);
  CHECK_EQ(parseCommand("TEST").kind, CMD_TEST);
  CHECK_EQ(parseCommand("test").kind, CMD_TEST);
  CHECK_EQ(parseCommand("Test ").kind, CMD_TEST);
  CHECK_EQ(parseCommand("?").kind, CMD_HELP);
  CHECK_EQ(parseCommand("").kind, CMD_EMPTY);
  CHECK_EQ(parseCommand("   ").kind, CMD_EMPTY);
  CHECK_EQ(parseCommand("TESTS").kind, CMD_UNKNOWN);
  CHECK_EQ(parseCommand("SS").kind, CMD_UNKNOWN);
  CHECK_EQ(parseCommand("hello").kind, CMD_UNKNOWN);
  CHECK_EQ(parseCommand("T2026-12-20 14:30:00").kind, CMD_UNKNOWN);  // needs the space after T
}

static void feedAll(LineCollector& lc, const char* s, int& lines, int& tooLong, char* last) {
  for (const char* p = s; *p; p++) {
    LineCollector::Result r = lc.feed(*p);
    if (r == LineCollector::LINE) {
      lines++;
      strcpy(last, lc.line());
    } else if (r == LineCollector::TOO_LONG) {
      tooLong++;
    }
  }
}

static void testLines() {
  LineCollector lc;
  int lines = 0, tooLong = 0;
  char last[64] = {0};
  CHECK(!lc.midLine());
  feedAll(lc, "T 2026-12-20 14:30:00\r\n", lines, tooLong, last);
  CHECK_EQ(lines, 2);  // the line, then an empty line from \n
  CHECK_EQ(parseCommand(last).kind, CMD_EMPTY);
  lines = 0;
  feedAll(lc, "T 2026-12-20 14:30:00\n", lines, tooLong, last);
  CHECK_EQ(lines, 1);
  CHECK(strcmp(last, "T 2026-12-20 14:30:00") == 0);
  feedAll(lc, "TES", lines, tooLong, last);
  CHECK(lc.midLine());
  feedAll(lc, "T\n", lines, tooLong, last);
  CHECK(!lc.midLine());
  CHECK_EQ(parseCommand(last).kind, CMD_TEST);
  // 32 characters fit, 33 are rejected and the collector recovers.
  lines = 0;
  feedAll(lc, "12345678901234567890123456789012\n", lines, tooLong, last);
  CHECK_EQ(lines, 1);
  CHECK_EQ(tooLong, 0);
  feedAll(lc, "123456789012345678901234567890123\n", lines, tooLong, last);
  CHECK_EQ(tooLong, 1);
  CHECK_EQ(lines, 1);
  feedAll(lc, "S\n", lines, tooLong, last);
  CHECK_EQ(lines, 2);
  CHECK_EQ(parseCommand(last).kind, CMD_STATUS);
  // No line ending: finish() ends the pending line once, then has nothing to end.
  CHECK_EQ(lc.finish(), LineCollector::PENDING);
  feedAll(lc, "T 2026-12-20 14:30:00", lines, tooLong, last);
  CHECK(lc.midLine());
  CHECK_EQ(lc.finish(), LineCollector::LINE);
  CHECK(!lc.midLine());
  CHECK_EQ(parseCommand(lc.line()).kind, CMD_SET_TIME);
  CHECK_EQ(lc.finish(), LineCollector::PENDING);
  // An over-long line without a line ending is discarded by finish() and the collector recovers.
  feedAll(lc, "123456789012345678901234567890123", lines, tooLong, last);
  CHECK_EQ(lc.finish(), LineCollector::TOO_LONG);
  CHECK(!lc.midLine());
  feedAll(lc, "?\n", lines, tooLong, last);
  CHECK_EQ(parseCommand(last).kind, CMD_HELP);
}

int main() {
  testNumerals();
  testLedRanges();
  testHours();
  testDrawing();
  testBrightness();
  testAverage();
  testPower();
  testSequence();
  testCalendarAndRtc();
  testParser();
  testLines();
  printf("%d checks, %d failures\n", checks, failures);
  return failures == 0 ? 0 : 1;
}
