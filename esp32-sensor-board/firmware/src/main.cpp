// Reads the AM2302 (DHT22) on the ESP32 sensor board and prints the
// temperature and humidity over serial every three seconds.
#include <Arduino.h>

#include "am2302.h"

namespace {

constexpr gpio_num_t kSensorPin = GPIO_NUM_15;  // U3 data line, pulled up by R1
constexpr uint32_t kReadPeriodMs = 3000;        // the sensor needs at least 2 s
constexpr uint32_t kEdgeTimeoutUs = 120;        // longest real pulse is 85 us

portMUX_TYPE g_mux = portMUX_INITIALIZER_UNLOCKED;

// Waits while the line stays at `level`. Returns how long that took in
// microseconds, or -1 if it never changed.
int32_t IRAM_ATTR waitWhile(int level) {
  const int64_t start = esp_timer_get_time();
  while (gpio_get_level(kSensorPin) == level) {
    if (esp_timer_get_time() - start > kEdgeTimeoutUs) return -1;
  }
  return static_cast<int32_t>(esp_timer_get_time() - start);
}

// Asks the sensor for a frame and records the 40 bit timings. Returns false if
// the sensor stops answering part-way.
bool readFrame(uint16_t low_us[am2302::kBits], uint16_t high_us[am2302::kBits]) {
  gpio_set_level(kSensorPin, 0);  // start signal: hold the line low for 1 ms
  delayMicroseconds(1100);

  // A frame takes about 5 ms. Interrupts are off for that long, because one
  // landing inside a pulse would turn a 0 into a 1.
  portENTER_CRITICAL(&g_mux);
  gpio_set_level(kSensorPin, 1);     // let go, R1 pulls the line up
  bool ok = waitWhile(0) >= 0 &&     // until the line has risen
            waitWhile(1) >= 0 &&     // until the sensor answers
            waitWhile(0) >= 0 &&     // its 80 us low
            waitWhile(1) >= 0;       // its 80 us high
  for (int i = 0; ok && i < am2302::kBits; ++i) {
    const int32_t low = waitWhile(0);
    const int32_t high = low < 0 ? -1 : waitWhile(1);
    ok = high >= 0;
    if (ok) {
      low_us[i] = static_cast<uint16_t>(low);
      high_us[i] = static_cast<uint16_t>(high);
    }
  }
  portEXIT_CRITICAL(&g_mux);
  return ok;
}

}  // namespace

void setup() {
  Serial.begin(115200);
  // Open drain: the board only ever pulls the line low. gpio_config() also
  // switches IO15 from its default JTAG function to a plain GPIO.
  gpio_config_t line = {};
  line.pin_bit_mask = 1ULL << kSensorPin;
  line.mode = GPIO_MODE_INPUT_OUTPUT_OD;
  gpio_set_level(kSensorPin, 1);
  ESP_ERROR_CHECK(gpio_config(&line));
  Serial.println("ESP32 sensor board, Rev B");
}

void loop() {
  delay(kReadPeriodMs);

  uint16_t low_us[am2302::kBits];
  uint16_t high_us[am2302::kBits];
  if (!readFrame(low_us, high_us)) {
    Serial.println("error: no answer from the AM2302, check U3 and R1");
    return;
  }

  am2302::Reading reading;
  switch (am2302::decode(low_us, high_us, &reading)) {
    case am2302::Status::Ok:
      Serial.printf("temperature: %.1f C, humidity: %.1f %%\n",
                    reading.temperature_c, reading.humidity_pct);
      break;
    case am2302::Status::BadChecksum:
      Serial.println("error: checksum mismatch, reading dropped");
      break;
    case am2302::Status::OutOfRange:
      Serial.println("error: value outside the sensor's range, reading dropped");
      break;
  }
}
