#include "app_led.h"

#include "app_config.h"

typedef struct
{
  GPIO_TypeDef *port;
  uint16_t pin;
} AppLedGpio_t;

static const AppLedGpio_t app_led_gpios[APP_LED_COUNT] =
{
  {GPIOE, GPIO_PIN_0},
  {GPIOE, GPIO_PIN_1},
  {GPIOE, GPIO_PIN_2},
  {GPIOE, GPIO_PIN_3},
  {GPIOE, GPIO_PIN_4},
  {GPIOE, GPIO_PIN_5},
  {GPIOE, GPIO_PIN_6},
  {GPIOE, GPIO_PIN_7},
};

static GPIO_PinState AppLed_GetOutputState(uint8_t is_on)
{
  return (is_on != 0U) ? APP_LED_ACTIVE_STATE : APP_LED_INACTIVE_STATE;
}

void AppLed_Init(void)
{
  AppLed_AllOff();
}

void AppLed_AllOff(void)
{
  AppLed_WriteMask(0U);
}

void AppLed_WriteMask(uint8_t mask)
{
  uint8_t index;

  for (index = 0U; index < APP_LED_COUNT; index++)
  {
    const uint8_t is_on = ((mask & (uint8_t)(1U << index)) != 0U) ? 1U : 0U;
    HAL_GPIO_WritePin(app_led_gpios[index].port,
                      app_led_gpios[index].pin,
                      AppLed_GetOutputState(is_on));
  }
}
