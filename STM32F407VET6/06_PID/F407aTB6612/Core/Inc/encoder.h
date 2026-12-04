#ifndef ENCODER_H
#define ENCODER_H

#include <stdint.h>

void Encoder_Init(void);
/* Signed count change since the preceding read. Keep its magnitude below 32768. */
int16_t Encoder_ReadDelta(void);

#endif
