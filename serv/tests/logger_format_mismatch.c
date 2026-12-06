#include <stdint.h>

#include "logger.h"

void
invalid_log_call(uint64_t value)
{
  log_info("%X\n", value);
}
