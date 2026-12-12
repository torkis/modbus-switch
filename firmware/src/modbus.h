/**
 * This file is part of the modbus-switch distribution (https://github.com/torkis/modbus-switch).
 * Copyright (c) 2019 Laszlo Torok.
 */

#ifndef __MODBUS_H_
#define __MODBUS_H_

#ifdef __cplusplus
extern "C" {
#endif

#include "main.h"

/**
 * Initialize the modbus subsystem.
 * @return True if succeeded, otherwise false.
 */
bool initModbus();

#ifdef __cplusplus
}
#endif

#endif /* __MODBUS_H_ */
