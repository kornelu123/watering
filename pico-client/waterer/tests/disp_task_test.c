#include "sched.h"

#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static uint64_t mock_time_us;
static char rows[4][17];

int disp_task(void);

int
add_task(task_ctx_t *task)
{
  (void)task;
  return 0;
}

uint64_t
hal_system_get_time_us(void)
{
  return mock_time_us;
}

void
hal_system_get_board_id(uint8_t *out_bytes)
{
  memset(out_bytes, 0xab, 8);
}

int
hal_qled_init(void)
{
  return 0;
}

void
hal_qled_disable(void)
{
}

void
hal_qled_set_string(const char *text, uint8_t row)
{
  assert(row < 4);
  snprintf(rows[row], sizeof(rows[row]), "%s", text);
}

void
hal_qled_draw(void)
{
}

int
main(int argc, char **argv)
{
  assert(argc == 3);
  mock_time_us = strtoull(argv[1], NULL, 10) * 1000000ULL;

  assert(disp_task() == 1000);
  assert(strcmp(rows[2], argv[2]) == 0);

  puts("uptime formatting test passed");
  return 0;
}
