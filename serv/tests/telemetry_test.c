#include <assert.h>
#include <stdint.h>
#include <string.h>

#include "telemetry.h"

int
main(void)
{
  char output[256];

  assert(format_telemetry_json(output, sizeof(output),
      UINT64_C(0x0123456789ABCDEF), 1234, 56, 78, 9012, 2345) > 0);
  assert(strcmp(output,
      "{\"device_id\": \"0123456789ABCDEF\",\"moisture_lvl\": 1234,"
      "\"battery_lvl\": 78,\"water_lvl\": 56,\"uptime\": 9012,"
      "\"temperature\": 2345}") == 0);

  assert(format_telemetry_json(output, sizeof(output), UINT64_C(0), 0, 0, 0, 0, -125) > 0);
  assert(strstr(output, "\"device_id\": \"0000000000000000\"") != NULL);
  assert(strstr(output, "\"temperature\": -125") != NULL);

  assert(format_telemetry_json(output, sizeof(output), UINT64_MAX, 0, 0, 0, 0, 0) > 0);
  assert(strstr(output, "\"device_id\": \"FFFFFFFFFFFFFFFF\"") != NULL);

  return 0;
}
