#include <gtest/gtest.h>

#include <cstdint>

extern "C" int running_slot_index(uint8_t slot_id);

TEST(RunningSlotTest, SelectsEachValidSlot)
{
  for (uint8_t slot_id = 0; slot_id < 3; ++slot_id) {
    EXPECT_EQ(running_slot_index(slot_id), slot_id);
  }
}

TEST(RunningSlotTest, FallsBackToFirstSlotForInvalidIds)
{
  EXPECT_EQ(running_slot_index(3), 0);
  EXPECT_EQ(running_slot_index(UINT8_MAX), 0);
}
