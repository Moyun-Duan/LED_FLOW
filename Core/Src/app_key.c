#include "app_key.h"

#include "app_config.h"

typedef struct
{
  GPIO_TypeDef *port;
  uint16_t pin;
} AppKeyGpio_t;

static const AppKeyGpio_t app_key_gpios[APP_KEY_COUNT] =
{
  {GPIOB, GPIO_PIN_0},
  {GPIOB, GPIO_PIN_1},
};

static uint8_t app_key_stable_states[APP_KEY_COUNT];
static uint8_t app_key_sample_states[APP_KEY_COUNT];
static uint8_t app_key_debounce_counts[APP_KEY_COUNT];
static volatile uint8_t app_key_pressed_events;

static uint8_t AppKey_ReadRawPressed(AppKeyId_t key)
{
  return (HAL_GPIO_ReadPin(app_key_gpios[key].port,
                           app_key_gpios[key].pin) == APP_KEY_PRESSED_STATE) ? 1U : 0U;
}

void AppKey_Init(void)
{
  uint8_t index;

  app_key_pressed_events = 0U;

  for (index = 0U; index < APP_KEY_COUNT; index++)
  {
    const uint8_t raw_pressed = AppKey_ReadRawPressed((AppKeyId_t)index);
    app_key_stable_states[index] = raw_pressed;
    app_key_sample_states[index] = raw_pressed;
    app_key_debounce_counts[index] = APP_KEY_DEBOUNCE_TICKS;
  }
}

void AppKey_Scan10ms(void)
{
  uint8_t index;

  for (index = 0U; index < APP_KEY_COUNT; index++)
  {
    const uint8_t raw_pressed = AppKey_ReadRawPressed((AppKeyId_t)index);

    if (raw_pressed == app_key_sample_states[index])
    {
      if (app_key_debounce_counts[index] < APP_KEY_DEBOUNCE_TICKS)
      {
        app_key_debounce_counts[index]++;
      }
    }
    else
    {
      app_key_sample_states[index] = raw_pressed;
      app_key_debounce_counts[index] = 1U;
    }

    if ((app_key_debounce_counts[index] >= APP_KEY_DEBOUNCE_TICKS) &&
        (app_key_stable_states[index] != app_key_sample_states[index]))
    {
      app_key_stable_states[index] = app_key_sample_states[index];

      if (app_key_stable_states[index] != 0U)
      {
        app_key_pressed_events |= (uint8_t)(1U << index);
      }
    }
  }
}

uint8_t AppKey_TakePressed(AppKeyId_t key)
{
  uint8_t pressed = 0U;

  if ((uint32_t)key < (uint32_t)APP_KEY_COUNT)
  {
    const uint8_t event_mask = (uint8_t)(1U << (uint32_t)key);
    const uint32_t primask = __get_PRIMASK();

    __disable_irq();
    if ((app_key_pressed_events & event_mask) != 0U)
    {
      app_key_pressed_events &= (uint8_t)(~event_mask);
      pressed = 1U;
    }
    if (primask == 0U)
    {
      __enable_irq();
    }
  }

  return pressed;
}
