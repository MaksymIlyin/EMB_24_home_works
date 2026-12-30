#ifndef ENCODER_H
#define ENCODER_H

#include <stdint.h>

void encoder_init(void);
int32_t encoder_get_steps(void);
void encoder_clear_steps(void);

#endif
