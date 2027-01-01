#include <inttypes.h>
#include <stdio.h>

#include "telemetry.h"

int
format_telemetry_json(char *output, size_t output_size, uint64_t pico_id,
                      uint16_t soil_moisture, uint8_t water_lvl,
                      uint8_t battery_lvl, uint32_t uptime,
                      int16_t temperature)
{
  return snprintf(output, output_size,
      "{"
      "\"device_id\": \"%016" PRIX64 "\","
      "\"moisture_lvl\": %u,"
      "\"battery_lvl\": %u,"
      "\"water_lvl\": %u,"
      "\"uptime\": %" PRIu32 ","
      "\"temperature\": %" PRId16
      "}", pico_id, soil_moisture, battery_lvl, water_lvl, uptime, temperature);
}
