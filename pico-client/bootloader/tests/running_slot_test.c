#include <assert.h>
#include <stddef.h>
#include <stdint.h>

#include "hal_memory.h"

static uint8_t running_slot_id;

watering_slot_t slot_storage[3];
watering_slot_t *slots[3] = {
  &slot_storage[0],
  &slot_storage[1],
  &slot_storage[2],
};

uint8_t
hal_memory_get_running_slot_id(void)
{
  return running_slot_id;
}

uint32_t hal_crc32(const void *data, size_t length)
{
  (void)data;
  (void)length;
  return 0;
}

void hal_crc_init(void) {}
void hal_crc_deinit(void) {}
void hal_bootloader_jump_to_app(const void *address) { (void)address; }
void hal_bootloader_tight_loop(void) {}

#define main bootloader_main
#include "../main.c"
#undef main

int
main(void)
{
  for (running_slot_id = 0; running_slot_id < 3; ++running_slot_id) {
    assert(get_running_slot() == slots[running_slot_id]);
  }

  running_slot_id = 3;
  assert(get_running_slot() == slots[0]);

  running_slot_id = UINT8_MAX;
  assert(get_running_slot() == slots[0]);

  return 0;
}
