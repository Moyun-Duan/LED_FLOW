#ifndef APP_LED_H
#define APP_LED_H

#include <stdint.h>

void AppLed_Init(void);
void AppLed_AllOff(void);
void AppLed_WriteMask(uint8_t mask);

#endif /* APP_LED_H */
