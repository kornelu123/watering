#pragma once

#include <stddef.h>
#include <stdint.h>

int format_telemetry_json(char *output, size_t output_size, uint64_t pico_id,
                          uint16_t soil_moisture, uint8_t water_lvl,
                          uint8_t battery_lvl, uint32_t uptime,
                          int16_t temperature);
