// Hardware-free controller logic, unit-tested on the PC (pio test -e native).
#pragma once
#include <stddef.h>
#include <stdint.h>

namespace core {

// ---------------------------------------------------------------- buttons
// Integrating debouncer: the state flips only after `threshold` equal samples.
class Debouncer {
 public:
  explicit Debouncer(uint8_t threshold = 5) : threshold_(threshold) {}
  // `rawPressed` is the electrical reading already inverted (true = pressed).
  bool update(bool rawPressed);
  bool pressed() const { return state_; }

 private:
  uint8_t threshold_;
  uint8_t count_ = 0;
  bool state_ = false;
};

// ---------------------------------------------------------------- sticks
struct AxisCalibration {
  int center = 2048;  // raw ADC value at rest (measured at boot)
  int min = 0;        // raw ADC value at full travel, low side
  int max = 4095;     // raw ADC value at full travel, high side
  int deadzone = 120; // raw counts around the centre treated as zero
};

// Maps a 12-bit ADC reading to -127..127 with a centre deadzone.
int8_t mapAxis(int raw, const AxisCalibration& cal, bool invert = false);

// Exponential moving average for noisy ADC readings (alpha = 1/2^shift).
class Smoother {
 public:
  explicit Smoother(uint8_t shift = 2) : shift_(shift) {}
  int update(int raw);

 private:
  uint8_t shift_;
  int32_t acc_ = -1;
};

// ---------------------------------------------------------------- d-pad
// HID hat switch: 0 = centre, 1 = up, then clockwise to 8 = up-left
// (same values as arduino-esp32 HAT_* constants).
uint8_t hatFromDpad(bool up, bool down, bool left, bool right);

// ---------------------------------------------------------------- app navigation
// Menu navigation sent to the Pi: the d-pad, or the left stick pushed past
// kNavThreshold on its dominant axis (Y negative = up). The d-pad wins.
enum class NavDir : uint8_t { None, Up, Down, Left, Right };
constexpr int8_t kNavThreshold = 80;
NavDir navDirection(bool up, bool down, bool left, bool right, int8_t x, int8_t y);
// "up", "down", "left", "right"; nullptr for None.
const char* navName(NavDir d);

// Fires once when a direction starts, then repeats while it is held.
constexpr uint32_t kNavFirstRepeatMs = 400;
constexpr uint32_t kNavRepeatMs = 120;
class NavRepeater {
 public:
  bool update(NavDir d, uint32_t nowMs);

 private:
  NavDir last_ = NavDir::None;
  uint32_t next_ = 0;
};

// ---------------------------------------------------------------- serial protocol
// One newline-terminated JSON object per line, at most kMaxLine bytes.
constexpr size_t kMaxLine = 512;

enum class MsgType { Invalid, Ping, Led, Trophy, Stats };

struct Message {
  MsgType type = MsgType::Invalid;
  int32_t seq = -1;
  uint8_t rgb[3] = {0, 0, 0};
  char grade = 0;  // 'P', 'G', 'S' or 'B' for trophy messages
  int8_t nearPct = -1;  // stats: progress of the closest platinum, -1 = unknown
};

// Parses one line. Returns false (and type Invalid) on unsupported input.
bool parseMessage(const char* line, size_t len, Message& out);

// Writes {"v":1,"type":"ack","seq":N} or an error reply into buf.
size_t formatAck(char* buf, size_t size, int32_t seq);
// Event sent to the Pi when a button that drives the app is pressed.
size_t formatButton(char* buf, size_t size, const char* name);
size_t formatError(char* buf, size_t size, int32_t seq, const char* code);

// Closest platinum at or above this progress makes the idle LEDs pulse gold.
constexpr int8_t kNearPlatinumPct = 90;

// Trophy grade to an RGB colour (unknown grade = white).
void gradeColor(char grade, uint8_t rgb[3]);

}  // namespace core
