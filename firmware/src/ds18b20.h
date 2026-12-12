/*
 * ds18b20.h
 *
 *  Created on: 2019. szept. 12.
 *      Author: Laci
 */

#ifndef DS18B20_H_
#define DS18B20_H_

#ifdef __cplusplus
extern "C" {
#endif

#include "main.h"

/**
 * @brief Initialize DS18B20 dallas sensor temperature measurement.
 * @return True, if succeeded.
 */
bool dsInit();

/**
 * @brief Start temperature measurement.
 * @return True, if succeeded.
 */
bool dsStart();

/**
 * @brief Finish temperature measurement.
 */
void dsFinish();

int16_t dsGetTemp();

#ifdef __cplusplus
}
#endif

#endif /* DS18B20_H_ */
