#include "xmc_gpio.h"
#include "xmc_ccu4.h"
#include "xmc1_scu.h"
#include "xmc_device.h"

#define MODULE_PTR     CCU40
#define SLICE_PTR      CCU40_CC41
#define SLICE_NUMBER   1

XMC_CCU4_SLICE_COMPARE_CONFIG_t g_timer_object =
{
  .timer_mode 		     = XMC_CCU4_SLICE_TIMER_COUNT_MODE_EA,
  .monoshot   		     = false,
  .shadow_xfer_clear   = 0U,
  .dither_timer_period = 0U,
  .dither_duty_cycle   = 0U,
  .prescaler_mode	     = XMC_CCU4_SLICE_PRESCALER_MODE_NORMAL,
  .mcm_enable		       = 0U,
  .prescaler_initval   = XMC_CCU4_SLICE_PRESCALER_1024,
  .float_limit		     = 0U,
  .dither_limit		     = 0U,
  .passive_level 	     = XMC_CCU4_SLICE_OUTPUT_PASSIVE_LEVEL_LOW,
  .timer_concatenation = 0U
};

volatile uint32_t g_timer_counter = 0;

const uint8_t morse_array[36][10] = {
  {1, 2, 3, 0, 0, 0, 0, 0, 0, 0},
  {3, 2, 1, 2, 1, 2, 1, 0, 0, 0},
  {3, 2, 1, 2, 3, 2, 1, 0, 0, 0},
  {0, 0, 0, 0, 0, 0, 0, 0, 0, 0},
  {0, 0, 0, 0, 0, 0, 0, 0, 0, 0},
  {0, 0, 0, 0, 0, 0, 0, 0, 0, 0},
  {0, 0, 0, 0, 0, 0, 0, 0, 0, 0},
  {0, 0, 0, 0, 0, 0, 0, 0, 0, 0},
  {0, 0, 0, 0, 0, 0, 0, 0, 0, 0},
  {0, 0, 0, 0, 0, 0, 0, 0, 0, 0},
  {0, 0, 0, 0, 0, 0, 0, 0, 0, 0},
  {0, 0, 0, 0, 0, 0, 0, 0, 0, 0},
};

void morse_execute(uint8_t letter)
{
  uint8_t test = 'A';
  uint8_t index = letter;

  while(test != index && test != 'Z')
    test++;

  if(test == index) {
    index -= 65;

    for(int i = 0; morse_array[index][i] != 0; i++) {
        g_timer_counter = 0;
        if(morse_array[index][i] == 1) {
          XMC_GPIO_SetOutputHigh(XMC_GPIO_PORT1, 1);
          while (g_timer_counter < 1)
            ;
        }
        else if(morse_array[index][i] == 2) {
          XMC_GPIO_SetOutputLow(XMC_GPIO_PORT1, 1);
          while (g_timer_counter < 1)
            ;
        }
        else {
          XMC_GPIO_SetOutputHigh(XMC_GPIO_PORT1, 1);
          while (g_timer_counter < 3)
            ;

        }
    }

  }   
}


void timer_init(void)
{
  // Enable CCU40 module
  XMC_CCU4_Init(MODULE_PTR, XMC_CCU4_SLICE_MCMS_ACTION_TRANSFER_PR_CR);

  /* Get the slice out of idle mode */
  XMC_CCU4_EnableClock(MODULE_PTR, SLICE_NUMBER);

  /* Start the prescaler and restore clocks to slices */
  XMC_CCU4_StartPrescaler(MODULE_PTR);

  /* Initialize the Slice */
  XMC_CCU4_SLICE_CompareInit(SLICE_PTR, &g_timer_object);

  /* Set 100ms period */
  XMC_CCU4_SLICE_SetTimerPeriodMatch(SLICE_PTR, 11718);

  /* Transfer shadow registers */
  XMC_CCU4_EnableShadowTransfer(MODULE_PTR,
      (uint32_t)XMC_CCU4_SHADOW_TRANSFER_SLICE_1);

  /* Enable period interrupt */
  XMC_CCU4_SLICE_EnableEvent(
      SLICE_PTR,
      XMC_CCU4_SLICE_IRQ_ID_PERIOD_MATCH
  );

  /* Route event to SR1 */
  XMC_CCU4_SLICE_SetInterruptNode(
      SLICE_PTR,
      XMC_CCU4_SLICE_IRQ_ID_PERIOD_MATCH,
      XMC_CCU4_SLICE_SR_ID_1
  );

  NVIC_SetPriority(CCU40_1_IRQn, 10);
  NVIC_EnableIRQ(CCU40_1_IRQn);

  /* Start timer */
  XMC_CCU4_SLICE_StartTimer(SLICE_PTR);
}

int main(void) {

  char msg[] = "ABC ABC";
  timer_init();

  const XMC_GPIO_CONFIG_t LED_config = \
        {.mode=XMC_GPIO_MODE_OUTPUT_PUSH_PULL,\
         .output_level=XMC_GPIO_OUTPUT_LEVEL_LOW,\
         .output_strength=XMC_GPIO_OUTPUT_STRENGTH_STRONG_SHARP_EDGE};

  XMC_GPIO_Init(XMC_GPIO_PORT1, 1, &LED_config);

  while(1) {
    if (g_timer_counter >= 10)
    {
      XMC_GPIO_ToggleOutput(XMC_GPIO_PORT1, 1);
      g_timer_counter = 0;
    }
  }
  return 0;
}


void CCU40_1_IRQHandler(void)
{
    XMC_CCU4_SLICE_ClearEvent(SLICE_PTR, XMC_CCU4_SLICE_IRQ_ID_PERIOD_MATCH);

    g_timer_counter++; // every 100ms
}
