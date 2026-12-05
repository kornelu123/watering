#include "hal_qled.h"
#include "hardware/i2c.h"

#include <assert.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#define TEST_DISPLAY_BYTES (128 * 4)

static i2c_hw_t test_i2c_hw;
i2c_inst_t test_i2c = { .hw = &test_i2c_hw };
static uint8_t rendered[TEST_DISPLAY_BYTES];

void
i2c_init(i2c_inst_t *instance, unsigned baudrate)
{
  (void)instance;
  (void)baudrate;
}

void
gpio_set_function(unsigned pin, unsigned function)
{
  (void)pin;
  (void)function;
}

void
gpio_pull_up(unsigned pin)
{
  (void)pin;
}

int
i2c_write_timeout_us(i2c_inst_t *instance, uint8_t address,
                     const uint8_t *data, size_t length, bool nostop,
                     unsigned timeout_us)
{
  (void)instance;
  (void)address;
  (void)nostop;
  (void)timeout_us;

  if (length == TEST_DISPLAY_BYTES + 1 && data[0] == 0x40) {
    memcpy(rendered, data + 1, TEST_DISPLAY_BYTES);
  }
  return (int)length;
}

int
main(void)
{
  static const uint8_t colon[8] = {
    0x00, 0x00, 0x24, 0x00, 0x00, 0x24, 0x00, 0x00
  };

  hal_qled_init();
  hal_qled_set_string("1:02", 0);
  hal_qled_draw();

  assert(memcmp(&rendered[5 + 8], colon, sizeof(colon)) == 0);
  assert(rendered[5 + 4 * 8] == 0);

  puts("OLED text test passed");
  return 0;
}
