#ifndef APP_CONFIG_H
#define APP_CONFIG_H

#include "main.h"

#define APP_LED_COUNT                  8U
#define APP_FLOW_TICK_MS               10U
#define APP_FLOW_AUTO_SINGLE_TICKS     (1000U / APP_FLOW_TICK_MS)
#define APP_FLOW_AUTO_DOUBLE_TICKS     (500U / APP_FLOW_TICK_MS)
#define APP_KEY_DEBOUNCE_TICKS         3U

#define APP_LED_ACTIVE_STATE           GPIO_PIN_SET
#define APP_LED_INACTIVE_STATE         GPIO_PIN_RESET
#define APP_KEY_PRESSED_STATE          GPIO_PIN_RESET

#endif /* APP_CONFIG_H */
