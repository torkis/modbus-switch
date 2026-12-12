/**
 * This file is part of the modbus-switch distribution (https://github.com/torkis/modbus-switch).
 * Copyright (c) 2019 Laszlo Torok.
 */

#ifndef __LED_H_
#define __LED_H_

#include "main.h"

void ledInit();

void ledTick();

void ledShowActivity();

void ledSetError(bool error);


#endif /* __LED_H_ */
