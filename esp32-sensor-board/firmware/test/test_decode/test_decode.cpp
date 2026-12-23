#include <unity.h>

#include "am2302.h"

using am2302::Reading;
using am2302::Status;

static uint16_t low_us[am2302::kBits];
static uint16_t high_us[am2302::kBits];

// Fills the pulse arrays the way the sensor would send these five bytes.
static void send(uint8_t a, uint8_t b, uint8_t c, uint8_t d, uint8_t sum,
                 uint16_t zero = 27, uint16_t one = 70, uint16_t low = 50) {
  const uint8_t frame[5] = {a, b, c, d, sum};
  for (int i = 0; i < am2302::kBits; ++i) {
    const bool bit = frame[i / 8] & (0x80 >> (i % 8));
    low_us[i] = low;
    high_us[i] = bit ? one : zero;
  }
}

void setUp() {}
void tearDown() {}

// The worked example in the AM2302 datasheet: 65.2 %RH and 35.1 C.
void test_datasheet_example() {
  send(0x02, 0x8C, 0x01, 0x5F, 0xEE);
  Reading r{};
  TEST_ASSERT_TRUE(am2302::decode(low_us, high_us, &r) == Status::Ok);
  TEST_ASSERT_FLOAT_WITHIN(0.01f, 65.2f, r.humidity_pct);
  TEST_ASSERT_FLOAT_WITHIN(0.01f, 35.1f, r.temperature_c);
}

// The top bit of the temperature is a sign, not two's complement.
void test_negative_temperature() {
  send(0x02, 0x8C, 0x80, 0x65, 0x73);
  Reading r{};
  TEST_ASSERT_TRUE(am2302::decode(low_us, high_us, &r) == Status::Ok);
  TEST_ASSERT_FLOAT_WITHIN(0.01f, -10.1f, r.temperature_c);
}

void test_bad_checksum_leaves_the_reading_alone() {
  send(0x02, 0x8C, 0x01, 0x5F, 0xEF);
  Reading r{1.0f, 2.0f};
  TEST_ASSERT_TRUE(am2302::decode(low_us, high_us, &r) == Status::BadChecksum);
  TEST_ASSERT_EQUAL_FLOAT(1.0f, r.temperature_c);
  TEST_ASSERT_EQUAL_FLOAT(2.0f, r.humidity_pct);
}

// A line stuck high reads as all ones: the checksum fails.
void test_stuck_high() {
  send(0xFF, 0xFF, 0xFF, 0xFF, 0xFF);
  Reading r{};
  TEST_ASSERT_FALSE(am2302::decode(low_us, high_us, &r) == Status::Ok);
}

// 125.0 %RH with a correct checksum is still not a real reading.
void test_impossible_humidity() {
  send(0x04, 0xE2, 0x01, 0x5F, 0x46);
  Reading r{};
  TEST_ASSERT_TRUE(am2302::decode(low_us, high_us, &r) == Status::OutOfRange);
}

// 90.0 C is above the sensor's 80 C limit.
void test_impossible_temperature() {
  send(0x02, 0x8C, 0x03, 0x84, 0x15);
  Reading r{};
  TEST_ASSERT_TRUE(am2302::decode(low_us, high_us, &r) == Status::OutOfRange);
}

// The slowest and fastest edges the datasheet allows still decode.
void test_timing_limits() {
  Reading r{};
  send(0x02, 0x8C, 0x01, 0x5F, 0xEE, 30, 68, 48);
  TEST_ASSERT_TRUE(am2302::decode(low_us, high_us, &r) == Status::Ok);
  send(0x02, 0x8C, 0x01, 0x5F, 0xEE, 22, 75, 55);
  TEST_ASSERT_TRUE(am2302::decode(low_us, high_us, &r) == Status::Ok);
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_datasheet_example);
  RUN_TEST(test_negative_temperature);
  RUN_TEST(test_bad_checksum_leaves_the_reading_alone);
  RUN_TEST(test_stuck_high);
  RUN_TEST(test_impossible_humidity);
  RUN_TEST(test_impossible_temperature);
  RUN_TEST(test_timing_limits);
  return UNITY_END();
}
