#ifndef HX711_H
#define HX711_H

#include <stdbool.h>
#include <stdint.h>

void HX711_init(void);
bool HX711_isReady(void);
bool HX711_readRaw(int32_t *result);

#endif