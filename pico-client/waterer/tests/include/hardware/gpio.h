#pragma once

#define GPIO_FUNC_I2C 3

void gpio_set_function(unsigned pin, unsigned function);
void gpio_pull_up(unsigned pin);
