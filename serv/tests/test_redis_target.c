#include <assert.h>
#include <stdio.h>

#include "../redis_target.h"

int main(void)
{
  pico_ctx_t contexts[3] = {0};
  contexts[0].pico_id = 0x10;
  contexts[1].pico_id = 0x20;
  contexts[2].pico_id = 0x30;

  assert(find_pico_by_id(contexts, 3, 0x20) == &contexts[1]);
  assert(find_pico_by_id(contexts, 3, 0x40) == NULL);

  puts("redis target routing: passed");
  return 0;
}
