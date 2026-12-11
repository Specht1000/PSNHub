// PSNHub input controller: USB HID gamepad + status LEDs + serial link to the Pi.
//
// The native USB port enumerates as a composite device:
//   - HID gamepad  (2 sticks, d-pad hat, 13 buttons)
//   - CDC serial   (newline-delimited JSON, see lib/core/src/core.h)
// UART0 (the "UART" USB port) keeps the debug console and is used for flashing.

#include <Adafruit_NeoPixel.h>
#include <Arduino.h>
#include <USB.h>
#include <USBHIDGamepad.h>
#include <string.h>

#include "core.h"
#include "pins.h"

namespace {

constexpr char kFirmwareVersion[] = "0.1.0";
constexpr uint32_t kLoopPeriodUs = 1000;      // 1 kHz scan
constexpr uint32_t kKeepAliveMs = 50;         // resend report even without changes
constexpr uint8_t kMaxBrightness = 64;        // caps LED current (spec: <= ~180 mA)
constexpr int kCalibrationSamples = 32;
constexpr int kInitialHalfRange = 1200;       // grows as the stick is moved

USBHIDGamepad gamepad;
USBCDC piLink;
Adafruit_NeoPixel leds(pins::LED_COUNT, pins::LED_DATA, NEO_GRB + NEO_KHZ800);

// ---------------------------------------------------------------- buttons
struct ButtonMap {
  uint8_t pin;
  int8_t hidButton;  // -1 = d-pad (goes to the hat switch)
};

// HID button numbers follow arduino-esp32 / Linux evdev naming:
// A = south, B = east, X = north, Y = west.
const ButtonMap kButtons[] = {
    {pins::BTN_SOUTH, BUTTON_A},       {pins::BTN_EAST, BUTTON_B},
    {pins::BTN_NORTH, BUTTON_X},       {pins::BTN_WEST, BUTTON_Y},
    {pins::BTN_L1, BUTTON_TL},         {pins::BTN_R1, BUTTON_TR},
    {pins::BTN_L2, BUTTON_TL2},        {pins::BTN_R2, BUTTON_TR2},
    {pins::BTN_SELECT, BUTTON_SELECT}, {pins::BTN_START, BUTTON_START},
    {pins::BTN_HOME, BUTTON_MODE},     {pins::BTN_L3, BUTTON_THUMBL},
    {pins::BTN_R3, BUTTON_THUMBR},
    {pins::DPAD_UP, -1},               {pins::DPAD_DOWN, -1},
    {pins::DPAD_LEFT, -1},             {pins::DPAD_RIGHT, -1},
};
constexpr size_t kButtonCount = sizeof(kButtons) / sizeof(kButtons[0]);
core::Debouncer debouncers[kButtonCount];

// ---------------------------------------------------------------- sticks
struct Axis {
  uint8_t pin;
  bool invert;
  core::AxisCalibration cal;
  core::Smoother smooth;
};
// Y axes are inverted so that "up" is negative, as HID expects.
Axis axes[4] = {
    {pins::LSTICK_X, false, {}, core::Smoother(2)},
    {pins::LSTICK_Y, true, {}, core::Smoother(2)},
    {pins::RSTICK_X, false, {}, core::Smoother(2)},
    {pins::RSTICK_Y, true, {}, core::Smoother(2)},
};

void calibrateAxes() {
  for (Axis& a : axes) {
    long sum = 0;
    for (int i = 0; i < kCalibrationSamples; ++i) {
      sum += analogRead(a.pin);
      delay(1);
    }
    a.cal.center = static_cast<int>(sum / kCalibrationSamples);
    a.cal.min = max(0, a.cal.center - kInitialHalfRange);
    a.cal.max = min(4095, a.cal.center + kInitialHalfRange);
  }
}

int8_t readAxis(Axis& a) {
  int raw = a.smooth.update(analogRead(a.pin));
  if (raw < a.cal.min) a.cal.min = raw;  // learn the real travel
  if (raw > a.cal.max) a.cal.max = raw;
  return core::mapAxis(raw, a.cal, a.invert);
}

// ---------------------------------------------------------------- LEDs
uint8_t baseColor[3] = {0, 0, 24};  // dim blue until the Pi talks to us
uint8_t flashColor[3] = {0, 0, 0};
uint32_t flashUntilMs = 0;
int8_t nearPct = -1;  // closest platinum progress, from the stats message

void showColor(const uint8_t rgb[3]) {
  for (uint8_t i = 0; i < pins::LED_COUNT; ++i) {
    leds.setPixelColor(i, leds.Color(rgb[0], rgb[1], rgb[2]));
  }
  leds.show();
}

void updateLeds(uint32_t nowMs) {
  static uint32_t lastMs = 0;
  if (nowMs - lastMs < 20) return;  // 50 Hz is plenty
  lastMs = nowMs;
  if (static_cast<int32_t>(flashUntilMs - nowMs) > 0) {
    bool on = ((flashUntilMs - nowMs) / 250) % 2 == 0;  // blink at 2 Hz
    static const uint8_t off[3] = {0, 0, 0};
    showColor(on ? flashColor : off);
  } else if (nearPct >= core::kNearPlatinumPct) {
    // Close to a platinum: slow 4 s breathing between the base colour and gold.
    static const uint8_t gold[3] = {255, 170, 0};
    uint32_t phase = nowMs % 4000;
    uint32_t level = phase < 2000 ? phase : 4000 - phase;  // 0..2000..0
    uint8_t mixed[3];
    for (int i = 0; i < 3; ++i) {
      mixed[i] = static_cast<uint8_t>((baseColor[i] * (2000 - level) + gold[i] * level) / 2000);
    }
    showColor(mixed);
  } else {
    showColor(baseColor);
  }
}

// ---------------------------------------------------------------- serial link
char lineBuf[core::kMaxLine + 1];
size_t lineLen = 0;
bool lineOverflow = false;

void reply(const char* text, size_t len) {
  if (len > 0 && piLink.availableForWrite() >= static_cast<int>(len)) {
    piLink.write(reinterpret_cast<const uint8_t*>(text), len);
  }
}

void handleLine() {
  char out[96];
  core::Message msg;
  lineBuf[lineLen] = '\0';
  if (!core::parseMessage(lineBuf, lineLen, msg)) {
    reply(out, core::formatError(out, sizeof(out), msg.seq, "bad_message"));
    return;
  }
  switch (msg.type) {
    case core::MsgType::Led:
      memcpy(baseColor, msg.rgb, sizeof(baseColor));
      break;
    case core::MsgType::Trophy:
      core::gradeColor(msg.grade, flashColor);
      flashUntilMs = millis() + 3000;
      break;
    case core::MsgType::Stats:
      nearPct = msg.nearPct;
      break;
    case core::MsgType::Ping:
    case core::MsgType::Invalid:
      break;
  }
  reply(out, core::formatAck(out, sizeof(out), msg.seq));
}

void pollLink() {
  while (piLink.available() > 0) {
    int c = piLink.read();
    if (c < 0) break;
    if (c == '\r') continue;
    if (c == '\n') {
      if (lineOverflow) {
        char out[96];
        reply(out, core::formatError(out, sizeof(out), -1, "too_long"));
      } else if (lineLen > 0) {
        handleLine();
      }
      lineLen = 0;
      lineOverflow = false;
    } else if (lineLen < core::kMaxLine) {
      lineBuf[lineLen++] = static_cast<char>(c);
    } else {
      lineOverflow = true;
    }
  }
}

// ---------------------------------------------------------------- report
struct Report {
  int8_t lx, ly, rx, ry;
  uint8_t hat;
  uint32_t buttons;
  bool operator!=(const Report& o) const {
    return lx != o.lx || ly != o.ly || rx != o.rx || ry != o.ry || hat != o.hat ||
           buttons != o.buttons;
  }
};

// Menu events for the app (the HID report alone does not reach Qt).
struct AppButton {
  int8_t hidButton;
  const char* name;
};
const AppButton kAppButtons[] = {
    {BUTTON_A, "confirm"}, {BUTTON_B, "back"}, {BUTTON_TL, "prev"},
    {BUTTON_TR, "next"},   {BUTTON_MODE, "home"},
};
core::NavRepeater navRepeater;

void sendAppEvents(const Report& r, const bool dpad[4]) {
  static uint32_t lastButtons = 0;
  char out[64];
  for (const AppButton& b : kAppButtons) {
    uint32_t mask = 1UL << b.hidButton;
    if ((r.buttons & mask) && !(lastButtons & mask))
      reply(out, core::formatButton(out, sizeof(out), b.name));
  }
  lastButtons = r.buttons;
  core::NavDir dir = core::navDirection(dpad[0], dpad[1], dpad[2], dpad[3], r.lx, r.ly);
  if (navRepeater.update(dir, millis()))
    reply(out, core::formatButton(out, sizeof(out), core::navName(dir)));
}

Report readReport() {
  Report r{};
  bool dpad[4] = {false, false, false, false};  // up, down, left, right
  int dpadIndex = 0;
  for (size_t i = 0; i < kButtonCount; ++i) {
    bool pressed = debouncers[i].update(digitalRead(kButtons[i].pin) == LOW);
    if (kButtons[i].hidButton < 0) {
      dpad[dpadIndex++] = pressed;
    } else if (pressed) {
      r.buttons |= 1UL << kButtons[i].hidButton;
    }
  }
  r.hat = core::hatFromDpad(dpad[0], dpad[1], dpad[2], dpad[3]);
  r.lx = readAxis(axes[0]);
  r.ly = readAxis(axes[1]);
  r.rx = readAxis(axes[2]);
  r.ry = readAxis(axes[3]);
  sendAppEvents(r, dpad);
  return r;
}

}  // namespace

void setup() {
  Serial.begin(115200);  // UART0 debug console
  for (const ButtonMap& b : kButtons) pinMode(b.pin, INPUT_PULLUP);

  analogReadResolution(12);
  analogSetAttenuation(ADC_11db);  // 0..~3.1 V range for 3.3 V pots
  calibrateAxes();                 // keep the sticks still while powering on

  leds.begin();
  leds.setBrightness(kMaxBrightness);
  showColor(baseColor);

  USB.productName("PSNHub Controller");
  USB.manufacturerName("SpechtHub");
  gamepad.begin();
  piLink.begin();
  USB.begin();

  Serial.printf("PSNHub controller firmware %s ready\n", kFirmwareVersion);
}

void loop() {
  static uint32_t lastScanUs = 0;
  static uint32_t lastSendMs = 0;
  static Report last{};

  uint32_t nowUs = micros();
  if (nowUs - lastScanUs >= kLoopPeriodUs) {
    lastScanUs = nowUs;
    Report r = readReport();
    uint32_t nowMs = millis();
    if (r != last || nowMs - lastSendMs >= kKeepAliveMs) {
      if (gamepad.send(r.lx, r.ly, r.rx, r.ry, 0, 0, r.hat, r.buttons)) {
        last = r;
        lastSendMs = nowMs;
      }
    }
  }

  pollLink();
  updateLeds(millis());
}
