// Decoder for the AM2302 (DHT22) single-wire frame. No Arduino code in here,
// so it can be tested on a computer.
#pragma once

#include <cstdint>

namespace am2302 {

constexpr int kBits = 40;

enum class Status { Ok, BadChecksum, OutOfRange };

struct Reading {
  float temperature_c;
  float humidity_pct;
};

// Turns 40 bit timings into a reading. Each bit is a low pulse of about 50 us
// followed by a high pulse: about 27 us for a 0 and about 70 us for a 1.
// `out` is written only when the result is Status::Ok.
Status decode(const uint16_t low_us[kBits], const uint16_t high_us[kBits],
              Reading* out);

}  // namespace am2302
