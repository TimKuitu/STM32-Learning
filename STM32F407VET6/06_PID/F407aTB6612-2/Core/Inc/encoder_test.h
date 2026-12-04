#ifndef ENCODER_TEST_H
#define ENCODER_TEST_H

#include "main.h"

/* The PD14 examples in this board's HAL projects use active-low LEDs. */
#ifndef STATUS_LED_ACTIVE_LOW
#define STATUS_LED_ACTIVE_LOW 1
#endif

void EncoderTest_Init(void);
void EncoderTest_Poll(int64_t count);

#endif
