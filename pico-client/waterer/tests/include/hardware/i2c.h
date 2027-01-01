#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define _u(value) value
#define PICO_ERROR_TIMEOUT (-1)
#define count_of(values) (sizeof(values) / sizeof((values)[0]))

typedef struct {
  int enable;
} i2c_hw_t;

typedef struct {
  i2c_hw_t *hw;
} i2c_inst_t;

extern i2c_inst_t test_i2c;
#define i2c0 (&test_i2c)

void i2c_init(i2c_inst_t *instance, unsigned baudrate);
int i2c_write_timeout_us(i2c_inst_t *instance, uint8_t address,
                         const uint8_t *data, size_t length, bool nostop,
                         unsigned timeout_us);
