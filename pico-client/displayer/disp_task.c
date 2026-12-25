#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "hal_display.h"
#include "text_renderer.h"
#include "sched.h"

#define WAIT_TIME 10000

extern volatile bool new_data;
extern uint8_t battery_level;
extern uint8_t water_level;
extern int16_t temp_level;
extern uint16_t moist_level;

typedef enum {
  STATE_CHECK_DATA,
  STATE_WAIT_FOR_SCREEN
} disp_state_t;

static disp_state_t current_state = STATE_CHECK_DATA;

int
disp_init(void)
{
  hal_display_init();
  clear_buffer();
  draw_string(10, 10, "Waiting for data");
  draw_logo();
  hal_display_write_framebuffer(framebuf);
  hal_display_trigger_refresh();
  hal_display_wait_until_idle();

  return -1;
}

int
disp_task(void)
{
  switch (current_state) {
    case STATE_CHECK_DATA:
      if (!new_data) {
        return WAIT_TIME;
      }
      new_data = false;

      clear_buffer();
      char buf[64];
      const int temp_abs = abs(temp_level);

      snprintf(buf, sizeof(buf),
               "Battery: %d%%\n"
               "Water: %d%%\n"
               "Temp: %s%d.%d C\n"
               "CH0 Moist: %u",
               battery_level, water_level,
               temp_level < 0 ? "-" : "", temp_abs / 100, (temp_abs % 100) / 10,
               moist_level);
      
      draw_string(5, 5, buf);
      draw_logo();

      hal_display_write_framebuffer(framebuf);
      hal_display_trigger_refresh();
      current_state = STATE_WAIT_FOR_SCREEN;
      return 100;

    case STATE_WAIT_FOR_SCREEN:
      if (hal_display_is_busy()) {
        return 100;
      }
      current_state = STATE_CHECK_DATA;
      return WAIT_TIME;
  }
  return WAIT_TIME;
}

REGISTER_TASK("Display task", 500, disp_task, disp_init, true);