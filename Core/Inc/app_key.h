#ifndef APP_KEY_H
#define APP_KEY_H

#include <stdint.h>

typedef enum
{
  APP_KEY_MODE = 0,
  APP_KEY_STEP,
  APP_KEY_COUNT
} AppKeyId_t;

void AppKey_Init(void);
void AppKey_Scan10ms(void);
uint8_t AppKey_TakePressed(AppKeyId_t key);

#endif /* APP_KEY_H */
