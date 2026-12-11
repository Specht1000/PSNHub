#include "core.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

namespace core {

// ---------------------------------------------------------------- buttons
bool Debouncer::update(bool rawPressed) {
  if (rawPressed == state_) {
    count_ = 0;
    return state_;
  }
  if (++count_ >= threshold_) {
    state_ = rawPressed;
    count_ = 0;
  }
  return state_;
}

// ---------------------------------------------------------------- sticks
int8_t mapAxis(int raw, const AxisCalibration& cal, bool invert) {
  int delta = raw - cal.center;
  int out = 0;
  if (delta > cal.deadzone) {
    int span = cal.max - cal.center - cal.deadzone;
    if (span < 1) span = 1;
    out = (delta - cal.deadzone) * 127 / span;
  } else if (delta < -cal.deadzone) {
    int span = cal.center - cal.min - cal.deadzone;
    if (span < 1) span = 1;
    out = (delta + cal.deadzone) * 127 / span;
  }
  if (out > 127) out = 127;
  if (out < -127) out = -127;
  return static_cast<int8_t>(invert ? -out : out);
}

int Smoother::update(int raw) {
  if (acc_ < 0) {
    acc_ = static_cast<int32_t>(raw) << shift_;
  } else {
    acc_ += raw - (acc_ >> shift_);
  }
  return static_cast<int>(acc_ >> shift_);
}

// ---------------------------------------------------------------- d-pad
uint8_t hatFromDpad(bool up, bool down, bool left, bool right) {
  if (up && down) up = down = false;        // opposite directions cancel
  if (left && right) left = right = false;
  if (up && right) return 2;
  if (down && right) return 4;
  if (down && left) return 6;
  if (up && left) return 8;
  if (up) return 1;
  if (right) return 3;
  if (down) return 5;
  if (left) return 7;
  return 0;
}

// ---------------------------------------------------------------- protocol
namespace {

// Finds `"key":` in line[0..len) and returns a pointer just after the colon.
const char* findKey(const char* line, size_t len, const char* key) {
  char pattern[24];
  int n = snprintf(pattern, sizeof(pattern), "\"%s\":", key);
  if (n <= 0 || static_cast<size_t>(n) >= sizeof(pattern)) return nullptr;
  size_t plen = static_cast<size_t>(n);
  if (len < plen) return nullptr;
  for (size_t i = 0; i + plen <= len; ++i) {
    if (memcmp(line + i, pattern, plen) == 0) return line + i + plen;
  }
  return nullptr;
}

bool readInt(const char* p, const char* end, long& out) {
  if (!p || p >= end) return false;
  char* stop = nullptr;
  out = strtol(p, &stop, 10);
  return stop != p && stop <= end;
}

bool readString(const char* p, const char* end, char* buf, size_t size) {
  if (!p || p >= end || *p != '"') return false;
  ++p;
  size_t i = 0;
  while (p < end && *p != '"') {
    if (i + 1 >= size) return false;
    buf[i++] = *p++;
  }
  if (p >= end) return false;
  buf[i] = '\0';
  return true;
}

}  // namespace

bool parseMessage(const char* line, size_t len, Message& out) {
  out = Message{};
  if (!line || len == 0 || len > kMaxLine) return false;
  const char* end = line + len;

  long version = 0;
  if (!readInt(findKey(line, len, "v"), end, version) || version != 1) return false;

  long seq = -1;
  if (readInt(findKey(line, len, "seq"), end, seq)) out.seq = static_cast<int32_t>(seq);

  char type[12];
  if (!readString(findKey(line, len, "type"), end, type, sizeof(type))) return false;

  if (strcmp(type, "ping") == 0) {
    out.type = MsgType::Ping;
  } else if (strcmp(type, "stats") == 0) {
    out.type = MsgType::Stats;
    // "near":["Title",95]: skip the (possibly escaped) title, read the percent.
    const char* p = findKey(line, len, "near");
    if (p && p < end && *p == '[' && p + 1 < end && p[1] == '"') {
      p += 2;
      while (p < end && *p != '"') p += (*p == '\\' && p + 1 < end) ? 2 : 1;
      if (p + 1 < end && p[1] == ',') {
        long pct = 0;
        if (readInt(p + 2, end, pct) && pct >= 0 && pct <= 100) out.nearPct = static_cast<int8_t>(pct);
      }
    }
  } else if (strcmp(type, "led") == 0) {
    const char* p = findKey(line, len, "rgb");
    if (!p || p >= end || *p != '[') return false;
    ++p;
    for (int i = 0; i < 3; ++i) {
      long v = 0;
      char* stop = nullptr;
      v = strtol(p, &stop, 10);
      if (stop == p || stop >= end || v < 0 || v > 255) return false;
      out.rgb[i] = static_cast<uint8_t>(v);
      p = stop;
      if (i < 2) {
        if (*p != ',') return false;
        ++p;
      }
    }
    if (*p != ']') return false;
    out.type = MsgType::Led;
  } else if (strcmp(type, "trophy") == 0) {
    char grade[3];
    if (!readString(findKey(line, len, "grade"), end, grade, sizeof(grade)) ||
        strlen(grade) != 1 || !strchr("PGSB", grade[0])) {
      return false;
    }
    out.grade = grade[0];
    out.type = MsgType::Trophy;
  } else {
    return false;
  }
  return true;
}

size_t formatAck(char* buf, size_t size, int32_t seq) {
  int n = snprintf(buf, size, "{\"v\":1,\"type\":\"ack\",\"seq\":%ld}\n",
                   static_cast<long>(seq));
  return n > 0 ? static_cast<size_t>(n) : 0;
}

NavDir navDirection(bool up, bool down, bool left, bool right, int8_t x, int8_t y) {
  if (up != down) return up ? NavDir::Up : NavDir::Down;
  if (left != right) return left ? NavDir::Left : NavDir::Right;
  int ax = x < 0 ? -x : x;
  int ay = y < 0 ? -y : y;
  if (ax < kNavThreshold && ay < kNavThreshold) return NavDir::None;
  if (ay >= ax) return y < 0 ? NavDir::Up : NavDir::Down;
  return x < 0 ? NavDir::Left : NavDir::Right;
}

const char* navName(NavDir d) {
  switch (d) {
    case NavDir::Up: return "up";
    case NavDir::Down: return "down";
    case NavDir::Left: return "left";
    case NavDir::Right: return "right";
    default: return nullptr;
  }
}

bool NavRepeater::update(NavDir d, uint32_t nowMs) {
  if (d == NavDir::None) {
    last_ = NavDir::None;
    return false;
  }
  if (d != last_) {
    last_ = d;
    next_ = nowMs + kNavFirstRepeatMs;
    return true;
  }
  if (static_cast<int32_t>(nowMs - next_) >= 0) {
    next_ = nowMs + kNavRepeatMs;
    return true;
  }
  return false;
}

size_t formatButton(char* buf, size_t size, const char* name) {
  int n = snprintf(buf, size, "{\"v\":1,\"type\":\"button\",\"name\":\"%s\"}\n", name);
  return n > 0 ? static_cast<size_t>(n) : 0;
}

size_t formatError(char* buf, size_t size, int32_t seq, const char* code) {
  int n = snprintf(buf, size, "{\"v\":1,\"type\":\"error\",\"seq\":%ld,\"code\":\"%s\"}\n",
                   static_cast<long>(seq), code);
  return n > 0 ? static_cast<size_t>(n) : 0;
}

void gradeColor(char grade, uint8_t rgb[3]) {
  switch (grade) {
    case 'P': rgb[0] = 120; rgb[1] = 170; rgb[2] = 255; break;  // platinum: icy blue
    case 'G': rgb[0] = 255; rgb[1] = 170; rgb[2] = 0;   break;  // gold
    case 'S': rgb[0] = 200; rgb[1] = 200; rgb[2] = 210; break;  // silver
    case 'B': rgb[0] = 205; rgb[1] = 100; rgb[2] = 40;  break;  // bronze
    default:  rgb[0] = 255; rgb[1] = 255; rgb[2] = 255; break;
  }
}

}  // namespace core
