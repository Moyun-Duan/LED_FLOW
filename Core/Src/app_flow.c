#include "app_flow.h"

#include <stdint.h>

#include "app_config.h"
#include "app_key.h"
#include "app_led.h"

typedef enum
{
  FLOW_MODE_AUTO_SINGLE = 0,
  FLOW_MODE_AUTO_DOUBLE,
  FLOW_MODE_MANUAL_SINGLE,
  FLOW_MODE_MANUAL_DOUBLE,
  FLOW_MODE_COUNT
} FlowMode_t;

static FlowMode_t app_flow_mode = FLOW_MODE_AUTO_SINGLE;
static uint8_t app_flow_index;
static uint16_t app_flow_auto_tick_count;
static volatile uint8_t app_flow_pending_ticks;

static uint8_t FlowApp_IsAutoMode(void)
{
  return ((app_flow_mode == FLOW_MODE_AUTO_SINGLE) ||
          (app_flow_mode == FLOW_MODE_AUTO_DOUBLE)) ? 1U : 0U;
}

static uint8_t FlowApp_IsManualMode(void)
{
  return ((app_flow_mode == FLOW_MODE_MANUAL_SINGLE) ||
          (app_flow_mode == FLOW_MODE_MANUAL_DOUBLE)) ? 1U : 0U;
}

static uint16_t FlowApp_GetAutoIntervalTicks(void)
{
  return (app_flow_mode == FLOW_MODE_AUTO_DOUBLE) ?
         APP_FLOW_AUTO_DOUBLE_TICKS :
         APP_FLOW_AUTO_SINGLE_TICKS;
}

static uint8_t FlowApp_BuildLedMask(void)
{
  uint8_t mask = (uint8_t)(1U << app_flow_index);

  if ((app_flow_mode == FLOW_MODE_AUTO_DOUBLE) ||
      (app_flow_mode == FLOW_MODE_MANUAL_DOUBLE))
  {
    const uint8_t next_index = (uint8_t)((app_flow_index + 1U) % APP_LED_COUNT);
    mask |= (uint8_t)(1U << next_index);
  }

  return mask;
}

static void FlowApp_Render(void)
{
  AppLed_WriteMask(FlowApp_BuildLedMask());
}

static void FlowApp_StepForward(void)
{
  app_flow_index++;
  if (app_flow_index >= APP_LED_COUNT)
  {
    app_flow_index = 0U;
  }

  FlowApp_Render();
}

static void FlowApp_ResetPattern(void)
{
  app_flow_index = 0U;
  app_flow_auto_tick_count = 0U;
  FlowApp_Render();
}

static void FlowApp_NextMode(void)
{
  app_flow_mode = (FlowMode_t)((uint32_t)app_flow_mode + 1U);
  if (app_flow_mode >= FLOW_MODE_COUNT)
  {
    app_flow_mode = FLOW_MODE_AUTO_SINGLE;
  }

  FlowApp_ResetPattern();
}

static uint8_t FlowApp_TakePendingTick(void)
{
  uint8_t has_tick = 0U;
  const uint32_t primask = __get_PRIMASK();

  __disable_irq();
  if (app_flow_pending_ticks > 0U)
  {
    app_flow_pending_ticks--;
    has_tick = 1U;
  }
  if (primask == 0U)
  {
    __enable_irq();
  }

  return has_tick;
}

static void FlowApp_Process10msTick(void)
{
  if (FlowApp_IsAutoMode() == 0U)
  {
    return;
  }

  app_flow_auto_tick_count++;
  if (app_flow_auto_tick_count >= FlowApp_GetAutoIntervalTicks())
  {
    app_flow_auto_tick_count = 0U;
    FlowApp_StepForward();
  }
}

void FlowApp_Init(void)
{
  app_flow_mode = FLOW_MODE_AUTO_SINGLE;
  app_flow_index = 0U;
  app_flow_auto_tick_count = 0U;
  app_flow_pending_ticks = 0U;

  AppLed_Init();
  AppKey_Init();
  FlowApp_Render();
}

void FlowApp_On10msTick(void)
{
  AppKey_Scan10ms();

  if (app_flow_pending_ticks < 255U)
  {
    app_flow_pending_ticks++;
  }
}

void FlowApp_Task(void)
{
  const uint8_t mode_pressed = AppKey_TakePressed(APP_KEY_MODE);
  uint8_t step_pressed = AppKey_TakePressed(APP_KEY_STEP);

  if (mode_pressed != 0U)
  {
    FlowApp_NextMode();
    step_pressed = 0U;
  }

  if ((step_pressed != 0U) && (FlowApp_IsManualMode() != 0U))
  {
    FlowApp_StepForward();
  }

  while (FlowApp_TakePendingTick() != 0U)
  {
    FlowApp_Process10msTick();
  }
}
