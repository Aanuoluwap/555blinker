#include "am2302.h"

namespace am2302 {

Status decode(const uint16_t low_us[kBits], const uint16_t high_us[kBits],
              Reading* out) {
  // Comparing each high pulse with its own low pulse, instead of with a fixed
  // number, keeps the result right when the timing drifts.
  uint8_t frame[kBits / 8] = {};
  for (int i = 0; i < kBits; ++i) {
    frame[i / 8] = static_cast<uint8_t>((frame[i / 8] << 1) |
                                        (high_us[i] > low_us[i] ? 1 : 0));
  }

  const uint8_t sum =
      static_cast<uint8_t>(frame[0] + frame[1] + frame[2] + frame[3]);
  if (sum != frame[4]) return Status::BadChecksum;

  // Both values are sent in tenths. The temperature's top bit is its sign.
  const float humidity = ((frame[0] << 8) | frame[1]) / 10.0f;
  float temperature = (((frame[2] & 0x7F) << 8) | frame[3]) / 10.0f;
  if (frame[2] & 0x80) temperature = -temperature;

  // The sensor covers 0 to 100 %RH and -40 to 80 C.
  if (humidity > 100.0f || temperature < -40.0f || temperature > 80.0f) {
    return Status::OutOfRange;
  }
  out->humidity_pct = humidity;
  out->temperature_c = temperature;
  return Status::Ok;
}

}  // namespace am2302
