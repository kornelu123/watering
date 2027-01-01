#include "sched.h"
#include "hal_adc.h"
#include "pins.h"

#define TEMP_TASK_TIMEOUT_MS  2000
#define TEMP_INPUT            4
#define ADC_VREF              3.3f
#define ADC_RANGE             4096

static int16_t temp_ccelc;

int16_t
get_temp_ccelc(void)
{
  return temp_ccelc;
}

int
temp_init(void)
{
  hal_adc_init();
  
  return 0;
}

int
temp_task(void)
{
  const float voltage = hal_adc_read_channel(TEMP_INPUT) * ADC_VREF / ADC_RANGE;
  const float temp_c = 27.0f - (voltage - 0.706f) / 0.001721f;

  temp_ccelc = (int16_t)(temp_c * 100);

  return TEMP_TASK_TIMEOUT_MS;  
}

REGISTER_TASK("Temperature task", TEMP_TASK_TIMEOUT_MS, temp_task, temp_init, true);