#include <gtest/gtest.h>

#include <cstddef>
#include <cstdint>
#include <cstring>

extern "C" {
#include "hal_qled.h"
#include "hardware/i2c.h"
}

namespace {

constexpr size_t kDisplayBytes = 128 * 4;
i2c_hw_t test_i2c_hw;
uint8_t rendered[kDisplayBytes];

}  // namespace

i2c_inst_t test_i2c = {&test_i2c_hw};

extern "C" void
i2c_init(i2c_inst_t *instance, unsigned baudrate)
{
  (void)instance;
  (void)baudrate;
}

extern "C" void
gpio_set_function(unsigned pin, unsigned function)
{
  (void)pin;
  (void)function;
}

extern "C" void
gpio_pull_up(unsigned pin)
{
  (void)pin;
}

extern "C" int
i2c_write_timeout_us(i2c_inst_t *instance, uint8_t address,
                     const uint8_t *data, size_t length, bool nostop,
                     unsigned timeout_us)
{
  (void)instance;
  (void)address;
  (void)nostop;
  (void)timeout_us;

  if (length == kDisplayBytes + 1 && data[0] == 0x40) {
    std::memcpy(rendered, data + 1, kDisplayBytes);
  }
  return static_cast<int>(length);
}

TEST(OledTextTest, RendersColonAndClearsTrailingCharacters)
{
  static constexpr uint8_t colon[8] = {
    0x00, 0x00, 0x24, 0x00, 0x00, 0x24, 0x00, 0x00
  };

  hal_qled_init();
  hal_qled_set_string("1:02", 0);
  hal_qled_draw();

  EXPECT_EQ(std::memcmp(&rendered[5 + 8], colon, sizeof(colon)), 0);
  EXPECT_EQ(rendered[5 + 4 * 8], 0);
}
