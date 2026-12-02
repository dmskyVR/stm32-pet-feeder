#ifndef I2C_H
#define I2C_H

#include "bsp.h"
#include <stdbool.h>

void I2C_init(void);
bool I2C_readRegisters(u8 deviceAddress, u8 startRegister, u8 *buffer, u8 length);
bool I2C_readRegister(u8 deviceAddress, u8 registerAddress, u8 *value);
bool I2C_writeRegisters(u8 deviceAddress, u8 startRegister, const u8 *buffer, u8 length);
#endif