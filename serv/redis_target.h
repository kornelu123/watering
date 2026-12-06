#pragma once

#include <stddef.h>
#include <stdint.h>

#include "serv.h"

static inline pico_ctx_t *find_pico_by_id(pico_ctx_t *pico_ctxs,
                                          size_t pico_count,
                                          uint64_t pico_id)
{
  for (size_t i = 0; i < pico_count; i++)
  {
    if (pico_ctxs[i].pico_id == pico_id)
    {
      return &pico_ctxs[i];
    }
  }

  return NULL;
}
