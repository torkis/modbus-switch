/*
 * onewire.h
 *
 *  Created on: 2019. szept. 12.
 *      Author: Laci
 */

#ifndef ONEWIRE_H_
#define ONEWIRE_H_

#ifdef __cplusplus
extern "C" {
#endif

#include "main.h"

/**
 * @brief Initialize OW library.
 */
void OW_init();

/**
 * @brief Enable OW communication.
 */
void OW_enable();

/**
 * @brief Disable OW communication.
 */
void OW_disable();

/**
 * @brief Perform a 1-Wire reset cycle.
 * @return True if a device responds with a presence pulse.
 */
bool OW_reset(void);


/**
 * Write a bit. The bus is always left powered at the end, see note in write() about that.
 *
 * @param v Input data, 0 if zero, 1 elsewhere
 */
void OW_write_bit(uint8_t v);

/**
 * Read a bit.
 * @return 0 if zero, 1 elsewhere
 */
uint8_t OW_read_bit();

/**
 * @brief Write byte to device
 */
void OW_write(uint8_t v);

/**
 * @brief Read a byte from device.
 */
uint8_t OW_read(void);

#ifdef __cplusplus
}
#endif

#endif /* ONEWIRE_H_ */
