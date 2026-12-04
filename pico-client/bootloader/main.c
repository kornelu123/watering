#include "hal_bootloader.h"
#include "hal_memory.h"
#include "hal_crc.h"

uint8_t
validate_crc(watering_slot_t *slot)
{
  const uint32_t exp_crc = hal_crc32(slot->data, SLOT_SIZE);

  return (slot->crc == exp_crc);
}

static watering_slot_t *
get_running_slot(void)
{
  const uint8_t slot_id = hal_memory_get_running_slot_id();

  if (slot_id >= (sizeof(slots) / sizeof(slots[0]))) {
    return slots[0];
  }

  return slots[slot_id];
}

int main();

//****************************************************************************
// This is normally provided as part of pico_stdlib so we have to provide it
// here if not we're not using it.
void exit(int ret)
{
  (void)ret;
  while (1){
    hal_bootloader_tight_loop();
  }
  main();
}

//****************************************************************************
// Replace the standard 'atexit' with an empty version to avoid pulling in
// additional code that we don't need anyway.
int atexit(void *a, void (*f)(void*), void *d)
{
  (void)a;
  (void)f;
  (void)d;
  return 0;
}

int main(void)
{
  hal_crc_init();

  watering_slot_t *slot = get_running_slot();

  if (validate_crc(slot)) {
    hal_crc_deinit();
    hal_bootloader_jump_to_app(slot);
  }

  return 0;
}
