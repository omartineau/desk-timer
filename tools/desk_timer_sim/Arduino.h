// Substitut minimal de l'API Arduino pour compiler l'écran du minuteur sur le Mac.
// Seul ce dont ui.cpp et settings.cpp ont besoin est fourni.
#pragma once

#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

// LVGL (en C) n'a besoin que de millis() pour son horloge.
#ifdef __cplusplus
extern "C" {
#endif
uint32_t millis(void);
#ifdef __cplusplus
}
#endif

#ifdef __cplusplus
#include <algorithm>
#include <functional>
#include <string>

using std::max;
using std::min;

#ifndef PI
#define PI 3.14159265358979f
#endif
#define constrain(amt, low, high) ((amt) < (low) ? (low) : ((amt) > (high) ? (high) : (amt)))
#define F(s) (s)

class String {
 public:
  String() = default;
  String(const char *s) : s_(s ? s : "") {}
  String(const std::string &s) : s_(s) {}
  String(char c) : s_(1, c) {}
  String(int v) : s_(std::to_string(v)) {}
  String(unsigned v) : s_(std::to_string(v)) {}
  String(long v) : s_(std::to_string(v)) {}
  String(unsigned long v) : s_(std::to_string(v)) {}
  String(unsigned char v) : s_(std::to_string(v)) {}  // Arduino : un uint8_t s'écrit en nombre

  const char *c_str() const { return s_.c_str(); }
  unsigned length() const { return (unsigned)s_.size(); }
  void toLowerCase() {
    // Minuscules ASCII seulement, comme Arduino.
    for (auto &ch : s_)
      if (ch >= 'A' && ch <= 'Z') ch = ch - 'A' + 'a';
  }
  bool operator==(const String &o) const { return s_ == o.s_; }
  bool operator!=(const String &o) const { return s_ != o.s_; }
  String &operator+=(const String &o) { s_ += o.s_; return *this; }
  String &operator+=(const char *o) { s_ += o; return *this; }

  friend String operator+(const String &a, const String &b) { return String(a.s_ + b.s_); }
  friend String operator+(const String &a, const char *b) { return String(a.s_ + b); }
  friend String operator+(const char *a, const String &b) { return String(std::string(a) + b.s_); }
  friend String operator+(const String &a, char b) { return String(a.s_ + b); }
  friend String operator+(const String &a, int b) { return String(a.s_ + std::to_string(b)); }
  friend String operator+(const String &a, unsigned b) { return String(a.s_ + std::to_string(b)); }
  friend String operator+(const String &a, long b) { return String(a.s_ + std::to_string(b)); }
  friend String operator+(const String &a, unsigned char b) { return String(a.s_ + std::to_string(b)); }

 private:
  std::string s_;
};

struct SerialShim {
  template <typename... A>
  void printf(const char *fmt, A... a) { ::printf(fmt, a...); }
  void println(const char *s) { ::printf("%s\n", s); }
};
extern SerialShim Serial;
#endif  // __cplusplus
