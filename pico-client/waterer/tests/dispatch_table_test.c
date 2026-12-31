#include <assert.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "dispatch_table.h"
#include "hal_memory.h"

hal_config_t shared;
hal_config_t ram_shared;

static unsigned watering_time_calls;
static unsigned start_watering_calls;
static unsigned threshold_calls;
static uint32_t last_watering_time;
static uint16_t last_threshold;

int set_watering_time(uint32_t ms)
{
  watering_time_calls++;
  last_watering_time = ms;
  return (ms == 0 || ms > MAX_WATERING_TIME_MS) ? -1 : 0;
}

void start_watering(void)
{
  start_watering_calls++;
}

void set_moist_thresh(uint16_t threshold)
{
  threshold_calls++;
  last_threshold = threshold;
}

uint16_t get_moist_lvl(void) { return 123; }
uint16_t get_temp_lvl(void) { return 456; }
uint64_t hal_system_get_time_us(void) { return 789000; }
uint32_t hal_network_get_ip_v4(void) { return 0x01020304; }

void hal_system_get_board_id(uint8_t *out_bytes)
{
  memset(out_bytes, 0xA5, sizeof(uint64_t));
}

void hal_flash_erase_page(uint32_t addr) { (void)addr; }
void hal_flash_write_page(uint32_t addr, const uint8_t *data, uint32_t len)
{
  (void)addr;
  (void)data;
  (void)len;
}

static void reset_calls(void)
{
  watering_time_calls = 0;
  start_watering_calls = 0;
  threshold_calls = 0;
}

static void test_payload_lengths(void)
{
  packet_t in = {0};
  packet_t out = {0};
  uint16_t out_len = 99;

  in.header.length = sizeof(trigger_water_ctx_t) - 1;
  assert(trigger_water(&in, &out, &out_len) == ACK_LEN_ERR);
  in.header.length = sizeof(trigger_water_ctx_t) + 1;
  assert(trigger_water(&in, &out, &out_len) == ACK_LEN_ERR);

  in.header.length = sizeof(set_watering_time_t) - 1;
  assert(set_watering_time_cmd(&in, &out, &out_len) == ACK_LEN_ERR);
  in.header.length = sizeof(set_watering_time_t) + 1;
  assert(set_watering_time_cmd(&in, &out, &out_len) == ACK_LEN_ERR);

  in.header.length = sizeof(set_watering_threshold_t) - 1;
  assert(set_water_thresh_cmd(&in, &out, &out_len) == ACK_LEN_ERR);
  in.header.length = sizeof(set_watering_threshold_t) + 1;
  assert(set_water_thresh_cmd(&in, &out, &out_len) == ACK_LEN_ERR);

  in.header.length = 1;
  assert(get_info_handle(&in, &out, &out_len) == ACK_LEN_ERR);
  assert(get_watering_ctx(&in, &out, &out_len) == ACK_LEN_ERR);

  in.header.length = MAX_NAME_LEN + 1;
  assert(set_name_handle(&in, &out, &out_len) == ACK_LEN_ERR);

  assert(watering_time_calls == 0);
  assert(start_watering_calls == 0);
  assert(threshold_calls == 0);
}

static void test_valid_water_commands(void)
{
  packet_t in = {0};
  packet_t out = {0};
  uint16_t out_len = 99;

  in.header.length = sizeof(trigger_water_ctx_t);
  in.data.trigger_water.time_ms = 2500;
  assert(trigger_water(&in, &out, &out_len) == ACK_OK);
  assert(out_len == 0);
  assert(watering_time_calls == 1);
  assert(start_watering_calls == 1);
  assert(last_watering_time == 2500);

  in.header.length = sizeof(set_watering_time_t);
  in.data.set_water.time_ms = 3600;
  assert(set_watering_time_cmd(&in, &out, &out_len) == ACK_OK);
  assert(watering_time_calls == 2);
  assert(last_watering_time == 3600);

  memset(in.data.buf, 0xCD, sizeof(in.data.buf));
  in.header.length = sizeof(set_watering_threshold_t);
  in.data.set_thresh.threshold = 0x1234;
  assert(set_water_thresh_cmd(&in, &out, &out_len) == ACK_OK);
  assert(threshold_calls == 1);
  assert(last_threshold == 0x1234);
}

static void test_invalid_sentinels(void)
{
  packet_t in = {0};
  packet_t out = {0};
  uint16_t out_len = 99;

  const uint32_t invalid[] = {0, MAX_WATERING_TIME_MS + 1, UINT32_MAX};

  reset_calls();
  for (size_t i = 0; i < sizeof(invalid) / sizeof(invalid[0]); i++) {
    in.header.length = sizeof(trigger_water_ctx_t);
    in.data.trigger_water.time_ms = invalid[i];
    assert(trigger_water(&in, &out, &out_len) == ACK_PARAM_ERR);

    in.header.length = sizeof(set_watering_time_t);
    in.data.set_water.time_ms = invalid[i];
    assert(set_watering_time_cmd(&in, &out, &out_len) == ACK_PARAM_ERR);
  }
  assert(start_watering_calls == 0);
}

int main(void)
{
  reset_calls();
  test_payload_lengths();
  test_valid_water_commands();
  test_invalid_sentinels();
  puts("dispatch_table tests passed");
  return 0;
}
