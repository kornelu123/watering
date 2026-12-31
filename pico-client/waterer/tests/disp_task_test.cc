#include <gtest/gtest.h>

#include <cstdint>
#include <cstdio>
#include <cstring>

extern "C" {
#include "../../common/sched.h"

int disp_task(void);
}

namespace {

uint64_t mock_time_us;
char rows[4][17];

}  // namespace

extern "C" int
add_task(task_ctx_t *task)
{
  (void)task;
  return 0;
}

extern "C" uint64_t
hal_system_get_time_us(void)
{
  return mock_time_us;
}

extern "C" void
hal_system_get_board_id(uint8_t *out_bytes)
{
  std::memset(out_bytes, 0xab, 8);
}

extern "C" int
hal_qled_init(void)
{
  return 0;
}

extern "C" void
hal_qled_disable(void)
{
}

extern "C" void
hal_qled_set_string(const char *text, uint8_t row)
{
  ASSERT_LT(row, 4);
  std::snprintf(rows[row], sizeof(rows[row]), "%s", text);
}

extern "C" void
hal_qled_draw(void)
{
}

TEST(DisplayTaskTest, FormatsUptime)
{
  struct TestCase {
    uint32_t seconds;
    const char *expected;
  };

  constexpr TestCase cases[] = {
    {59, "0000:00:59"},
    {60, "0000:01:00"},
    {3599, "0000:59:59"},
    {3600, "0001:00:00"},
    {3661, "0001:01:01"},
  };

  for (const auto &test_case : cases) {
    mock_time_us = static_cast<uint64_t>(test_case.seconds) * 1000000ULL;
    ASSERT_EQ(disp_task(), 1000);
    EXPECT_STREQ(rows[2], test_case.expected);
  }
}
