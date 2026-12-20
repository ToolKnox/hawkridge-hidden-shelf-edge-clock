// Hidden Shelf Edge LED Clock - firmware for an Arduino Nano (ATmega328P).
// Firmware written by Hawkridge, not by the original designer. MIT licence, see ../LICENSE.
//
// Hardware: 207 WS2812B clock-face LEDs on D6, 12 downlight LEDs on D5, DS3231 real-time clock on I2C (A4/A5),
// light sensor module AO on A0. Settings are in config.h; the display and command logic is in clock_logic.h.
// Serial console at 9600 baud, line ending Newline: T YYYY-MM-DD HH:MM:SS, S, TEST, ?

#include <Adafruit_NeoPixel.h>
#include <Wire.h>

#include "clock_logic.h"
#include "config.h"

using namespace shelfclock;

Adafruit_NeoPixel faceStrip(kFaceLeds, PIN_FACE_DATA, NEO_GRB + NEO_KHZ800);
Adafruit_NeoPixel downStrip(kDownLeds, PIN_DOWN_DATA, NEO_GRB + NEO_KHZ800);

// ---- Timing ----------------------------------------------------------------------------------------------------
const uint16_t kSampleEveryMs = 250;   // light sample + RTC read
const uint16_t kRefreshEveryMs = 1000; // redraw even if nothing changed
const uint16_t kSerialQuietMs = 300;   // no LED update this soon after a serial character (show() blocks interrupts)
const uint16_t kLineTimeoutMs = 1000;  // a line with no line ending is ended after this quiet gap
const uint8_t kBrightnessStep = 6;     // max face brightness change per sample
const uint8_t kNoTimeBrightness = 20;  // dim bars while the time is unknown

// ---- State -----------------------------------------------------------------------------------------------------
enum RtcState : uint8_t { RTC_OK, RTC_MISSING, RTC_LOST_POWER, RTC_BAD_DATA };

struct {
  RtcState rtc = RTC_MISSING;
  RtcState rtcReported = RTC_OK;  // last state printed on serial
  DateTime now = {2000, 1, 1, 0, 0, 0};
  uint16_t lightRaw = 0;
  uint8_t wantedBrightness = kMaxFaceBrightness;  // from the light sensor, smoothed
  uint8_t shownBrightness = 0;                    // after the current cap
  uint32_t estimateMa = 0;
  FaceState lastFace = {false, 255, 255, false};
  uint8_t lastShownBrightness = 255;
  uint32_t lastSampleMs = 0;
  uint32_t lastShowMs = 0;
  uint32_t lastSerialMs = 0;
  bool redrawDown = true;
  int8_t testStep = -1;  // -1 = clock mode
  uint32_t testStepMs = 0;
} app;

LightAverage lightAverage;
LineCollector serialLine;

// NeoPixel sink for drawFace().
struct FaceWriter {
  void set(uint16_t i, uint32_t rgb) { faceStrip.setPixelColor(i, rgb); }
};

// ---- DS3231 ----------------------------------------------------------------------------------------------------
static bool rtcReadRegisters(uint8_t first, uint8_t* out, uint8_t count) {
  Wire.beginTransmission(kRtcAddress);
  Wire.write(first);
  if (Wire.endTransmission() != 0) return false;
  if (Wire.requestFrom(kRtcAddress, count) != count) return false;
  for (uint8_t i = 0; i < count; i++) out[i] = Wire.read();
  return true;
}

static bool rtcWriteRegisters(uint8_t first, const uint8_t* data, uint8_t count) {
  Wire.beginTransmission(kRtcAddress);
  Wire.write(first);
  for (uint8_t i = 0; i < count; i++) Wire.write(data[i]);
  return Wire.endTransmission() == 0;
}

static void readClockChip() {
  uint8_t regs[16];  // 0x00-0x0F
  if (!rtcReadRegisters(0x00, regs, sizeof(regs))) {
    app.rtc = RTC_MISSING;
    return;
  }
  if (regs[kRtcStatusReg] & kRtcOscStoppedBit) {
    app.rtc = RTC_LOST_POWER;
    return;
  }
  DateTime t;
  if (!decodeRtc(regs, t)) {
    app.rtc = RTC_BAD_DATA;
    return;
  }
  app.now = t;
  app.rtc = RTC_OK;
}

// Only called for a range-checked T command.
static bool setClockChip(const DateTime& t) {
  uint8_t regs[kRtcTimeRegs];
  encodeRtc(t, regs);
  if (!rtcWriteRegisters(0x00, regs, kRtcTimeRegs)) return false;
  uint8_t ctrlStatus[2];
  if (!rtcReadRegisters(kRtcControlReg, ctrlStatus, 2)) return false;
  ctrlStatus[0] &= (uint8_t)~kRtcOscDisableBit;  // keep the oscillator running on the coin cell
  ctrlStatus[1] &= (uint8_t)~kRtcOscStoppedBit;  // the time is valid again
  return rtcWriteRegisters(kRtcControlReg, ctrlStatus, 2);
}

// ---- Serial output ---------------------------------------------------------------------------------------------
static void print2(uint8_t v) {
  if (v < 10) Serial.print('0');
  Serial.print(v);
}

static void printDateTime(const DateTime& t) {
  Serial.print(t.year);
  Serial.print('-');
  print2(t.month);
  Serial.print('-');
  print2(t.day);
  Serial.print(' ');
  print2(t.hour);
  Serial.print(':');
  print2(t.minute);
  Serial.print(':');
  print2(t.second);
}

static void printRtcProblem(RtcState s) {
  switch (s) {
    case RTC_MISSING: Serial.println(F("Clock module not found: check DS3231 SDA->A4, SCL->A5, VCC and GND.")); break;
    case RTC_LOST_POWER: Serial.println(F("Clock module lost its time (coin cell flat or missing): send T.")); break;
    case RTC_BAD_DATA: Serial.println(F("Clock module returned an invalid time: send T.")); break;
    default: break;
  }
}

static void printHelp() {
  Serial.println(F("Commands (9600 baud, line ending Newline):"));
  Serial.println(F("  T YYYY-MM-DD HH:MM:SS  set the clock, 24-hour time, e.g. T 2026-12-20 14:30:00"));
  Serial.println(F("  S                      status: time, light reading, brightness, estimated current"));
  Serial.println(F("  TEST                   light each strip in chain order, then each downlight"));
  Serial.println(F("  ?                      this list"));
}

static void printStatus() {
  Serial.print(F("Time: "));
  if (app.rtc == RTC_OK) {
    printDateTime(app.now);
    Serial.println();
  } else {
    Serial.println(F("unknown"));
    printRtcProblem(app.rtc);
  }
  Serial.print(F("Light: raw "));
  Serial.print(app.lightRaw);
  Serial.print(F(", average "));
  Serial.println(lightAverage.mean());
  Serial.print(F("Brightness: "));
  Serial.print(app.shownBrightness);
  Serial.print(F(" (sensor wants "));
  Serial.print(app.wantedBrightness);
  Serial.println(F(", max 200)"));
  Serial.print(F("Estimated LED current: "));
  Serial.print(app.estimateMa);
  Serial.print(F(" mA (limit "));
  Serial.print((uint32_t)POWER_LIMIT_MA);
  Serial.println(F(" mA)"));
}

static void runCommand(const char* text) {
  Command cmd = parseCommand(text);
  switch (cmd.kind) {
    case CMD_EMPTY: break;
    case CMD_SET_TIME:
      if (setClockChip(cmd.time)) {
        readClockChip();
        Serial.print(F("OK "));
        if (app.rtc == RTC_OK) printDateTime(app.now);
        Serial.println();
      } else {
        Serial.println(F("ERR could not write the clock module"));
        printRtcProblem(RTC_MISSING);
      }
      break;
    case CMD_BAD_TIME:
      Serial.println(F("ERR use T YYYY-MM-DD HH:MM:SS with a real date, years 2000-2099"));
      break;
    case CMD_STATUS: printStatus(); break;
    case CMD_TEST:
      app.testStep = 0;
      app.testStepMs = millis() - kTestStepMs;  // first step at once
      Serial.println(F("TEST: strips 1-23, then downlights 1-12"));
      break;
    case CMD_HELP: printHelp(); break;
    default:
      Serial.print(F("? unknown: "));
      Serial.println(text);
      printHelp();
      break;
  }
}

static void handleLine(LineCollector::Result r) {
  if (r == LineCollector::LINE) runCommand(serialLine.line());
  else if (r == LineCollector::TOO_LONG) Serial.println(F("ERR line too long"));
}

static void readSerial() {
  while (Serial.available() > 0) {
    char c = (char)Serial.read();
    app.lastSerialMs = millis();
    handleLine(serialLine.feed(c));
  }
  // A line without a line ending ends after a quiet gap, so it cannot pause the LED updates forever.
  if (serialLine.midLine() && millis() - app.lastSerialMs >= kLineTimeoutMs) handleLine(serialLine.finish());
}

// show() turns interrupts off for about 6 ms on the face chain; hold LED updates while a line is coming in.
static bool serialQuiet() {
  return !serialLine.midLine() && (millis() - app.lastSerialMs >= kSerialQuietMs);
}

// ---- Drawing ---------------------------------------------------------------------------------------------------
static uint32_t downlightTotal() {
  return DOWNLIGHTS_ENABLED ? (uint32_t)kDownLeds * channelSum(COLOUR_DOWNLIGHTS) : 0;
}

static void showDownlights() {
  downStrip.setBrightness(DOWNLIGHT_BRIGHTNESS);
  for (uint8_t i = 0; i < kDownLeds; i++) downStrip.setPixelColor(i, DOWNLIGHTS_ENABLED ? COLOUR_DOWNLIGHTS : 0);
  downStrip.show();
}

static void showClock(bool force) {
  FaceState face;
  face.timeKnown = (app.rtc == RTC_OK);
  face.hour24 = face.timeKnown ? app.now.hour : 0;
  face.minute = face.timeKnown ? app.now.minute : 0;
  face.barsOn = face.timeKnown ? false : ((millis() / 1000) % 2 == 0);

  uint8_t wanted = face.timeKnown ? app.wantedBrightness : kNoTimeBrightness;
  CountingSink counter;
  uint32_t faceTotal = drawFace(counter, face, COLOUR_MINUTES, COLOUR_HOURS, MIDNIGHT_SHOWS_ZERO);
  uint8_t downB = DOWNLIGHTS_ENABLED ? DOWNLIGHT_BRIGHTNESS : 0;
  uint8_t b = capFaceBrightness(faceTotal, wanted, downlightTotal(), downB, POWER_LIMIT_MA);

  bool changed = face.timeKnown != app.lastFace.timeKnown || face.hour24 != app.lastFace.hour24 ||
                 face.minute != app.lastFace.minute || face.barsOn != app.lastFace.barsOn ||
                 b != app.lastShownBrightness;
  if (!changed && !force) return;
  if (!serialQuiet()) return;

  faceStrip.setBrightness(b);
  FaceWriter writer;
  drawFace(writer, face, COLOUR_MINUTES, COLOUR_HOURS, MIDNIGHT_SHOWS_ZERO);
  faceStrip.show();
  if (app.redrawDown || force) {
    showDownlights();
    app.redrawDown = false;
  }
  app.shownBrightness = b;
  app.estimateMa = estimateMilliamps(faceTotal, b, downlightTotal(), downB);
  app.lastFace = face;
  app.lastShownBrightness = b;
  app.lastShowMs = millis();
}

static void runTestStep() {
  if (millis() - app.testStepMs < kTestStepMs) return;  // each step stays lit for 300 ms
  if (!serialQuiet()) return;
  if (app.testStep >= (int8_t)kTestSteps) {
    app.testStep = -1;
    app.redrawDown = true;
    app.lastShownBrightness = 255;  // force a full redraw of the clock
    Serial.println(F("TEST done"));
    return;
  }
  TestLight t = testLight((uint8_t)app.testStep);
  faceStrip.clear();
  downStrip.clear();
  faceStrip.setBrightness(kTestBrightness);
  downStrip.setBrightness(kTestBrightness);
  Adafruit_NeoPixel& chain = t.onFace ? faceStrip : downStrip;
  for (uint8_t i = 0; i < t.count; i++) chain.setPixelColor(t.first + i, 0xFFFFFFUL);
  faceStrip.show();
  downStrip.show();
  Serial.print(t.onFace ? F("strip ") : F("downlight "));
  Serial.println(t.onFace ? (app.testStep + 1) : (app.testStep - kFaceStrips + 1));
  app.estimateMa = estimateMilliamps((uint32_t)t.count * channelSum(0xFFFFFFUL), kTestBrightness, 0, 0);
  app.testStep++;
  app.testStepMs = millis();
}

// ---- Arduino entry points --------------------------------------------------------------------------------------
void setup() {
  // LEDs off before anything else.
  faceStrip.begin();
  downStrip.begin();
  faceStrip.clear();
  downStrip.clear();
  faceStrip.show();
  downStrip.show();

  Serial.begin(9600);
  Wire.begin();
  Wire.setWireTimeout(3000, true);  // a stuck I2C bus must not freeze the clock

  pinMode(PIN_LIGHT_SENSOR, INPUT);
  app.lightRaw = analogRead(PIN_LIGHT_SENSOR);
  lightAverage.add(app.lightRaw);
  app.wantedBrightness = brightnessForLight(lightAverage.mean());

  Serial.println(F("Hidden Shelf Edge Clock - firmware by Hawkridge. Type ? for commands."));
  readClockChip();
  app.rtcReported = app.rtc;
  if (app.rtc != RTC_OK) printRtcProblem(app.rtc);
  app.lastSampleMs = millis();
  showClock(true);
}

void loop() {
  readSerial();
  uint32_t now = millis();

  if (now - app.lastSampleMs >= kSampleEveryMs) {
    app.lastSampleMs = now;
    app.lightRaw = analogRead(PIN_LIGHT_SENSOR);
    lightAverage.add(app.lightRaw);
    app.wantedBrightness =
        stepTowards(app.wantedBrightness, brightnessForLight(lightAverage.mean()), kBrightnessStep);
    readClockChip();
    if (app.rtc != app.rtcReported) {
      if (app.rtc == RTC_OK) Serial.println(F("Clock module OK."));
      else printRtcProblem(app.rtc);
      app.rtcReported = app.rtc;
    }
  }

  if (app.testStep >= 0) {
    runTestStep();
    return;
  }
  showClock(now - app.lastShowMs >= kRefreshEveryMs);
}
