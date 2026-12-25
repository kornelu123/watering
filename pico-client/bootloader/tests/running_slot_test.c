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
running_slot_index(uint8_t slot_id)
{
  running_slot_id = slot_id;
  watering_slot_t *running_slot = get_running_slot();

  for (int i = 0; i < 3; ++i) {
    if (running_slot == slots[i]) {
      return i;
    }
  }

  return -1;
}
