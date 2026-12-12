/**
 * This file is part of the modbus-switch distribution (https://github.com/torkis/modbus-switch).
 * Copyright (c) 2019 Laszlo Torok.
 */

#ifndef __TEMPERATURE_H_
#define __TEMPERATURE_H_

#ifdef __cplusplus
extern "C" {
#endif

#include "main.h"

/**
 * @brief Initialize STM32 sensors reading module.
 */
void sensorsInit();

/**
 * @brief Start sensors reading. This function starts the ADC conversion with DMA request.
 */
void sensorsStart();

/**
 * @brief Sensor measurement was completed. Called by DMA IT when measurement values transfered to buffer.
 */
void sensorsCompleted();

/**
 * @brief Returns the measured internal temperature.
 */
int16_t sensorsGetTemp();

/**
 * @brief Returns the measured VDDA.
 */
int16_t sensorsGetVdda();

/**
 * @brief Returns the measured VIN.
 */
int16_t sensorsGetVin();


#ifdef __cplusplus
}
#endif

#endif /* __TEMPERATURE_H_ */
