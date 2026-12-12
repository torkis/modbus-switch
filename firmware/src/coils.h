/**
 * This file is part of the modbus-switch distribution (https://github.com/torkis/modbus-switch).
 * Copyright (c) 2019 Laszlo Torok.
 */

#ifndef __COILS_H_
#define __COILS_H_

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>
#include <stdbool.h>

/**
 * @brief Initialize modbus coils.
 * @param count Coint of coils to initialize.
 */
bool initCoils(uint8_t count);

/**
 * Returns the coil count.
 * @return Count of coils.
 */
uint8_t getCoilCount();

/**
 * @brief Get the number of coil changes.
 * @return number of coil changes.
 */
uint32_t getCoilChanges();

/**
 * @brief Get the coil state
 *
 * @param id Coil index, started from zero.
 * @return Returns true if coil is switched on, false otherwise.
 */
bool getCoilState(uint8_t id);

/**
 * @brief Set the Coil state
 *
 * @param id Coil index, started from zero.
 * @param value Coil state
 * @return True, if coil state was changed, otherwise false.
 */
bool setCoilState(uint8_t id, bool value);

#ifdef __cplusplus
}
#endif

#endif /* __COILS_H_ */
