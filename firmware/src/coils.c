/**
 * This file is part of the modbus-switch distribution (https://github.com/torkis/modbus-switch).
 * Copyright (c) 2019 Laszlo Torok.
 */

#include "stm32f0xx_ll_gpio.h"
#include "coils.h"
#include "conf.h"
#include "main.h"

/**
 * @brief Number of coil changes.
 */
uint32_t g_coilChanges = 0;

/**
 * @brief Coil pin definition
 */
typedef struct {
	GPIO_TypeDef *gpioX;
	uint16_t gpioPin;
} CoilPinDef;

/**
 * @brief All coil pins.
 */
const CoilPinDef g_coilPins[] = {
	{ COIL_0_GPIO, COIL_0_PIN },
	{ COIL_1_GPIO, COIL_1_PIN },
	{ COIL_2_GPIO, COIL_2_PIN },
	{ COIL_3_GPIO, COIL_3_PIN },
	{ COIL_4_GPIO, COIL_4_PIN },
	{ COIL_5_GPIO, COIL_5_PIN },
	{ COIL_6_GPIO, COIL_6_PIN },
	{ COIL_7_GPIO, COIL_7_PIN },
};

/**
 * @brief Number of coils.
 */
uint8_t g_coilCount = 0;

uint8_t getCoilCount() {
	return g_coilCount;
}

bool getCoilState(uint8_t id) {
	if (id >= g_coilCount) {
		return false;
	}

	const CoilPinDef *pCoilDef = g_coilPins + id;
	return LL_GPIO_IsOutputPinSet(pCoilDef->gpioX, pCoilDef->gpioPin);
}

bool setCoilState(uint8_t id, bool value) {
	if (id >= g_coilCount) {
		return false;
	}

	const CoilPinDef *pCoilDef = g_coilPins + id;
	if (value) {
		LL_GPIO_SetOutputPin(pCoilDef->gpioX, pCoilDef->gpioPin);
	}
	else {
		LL_GPIO_ResetOutputPin(pCoilDef->gpioX, pCoilDef->gpioPin);
	}

	g_coilChanges++;
	return true;
}

uint32_t getCoilChanges() {
	return g_coilChanges;
}

bool initCoils(uint8_t count) {

	if (count > (sizeof(g_coilPins) / sizeof(CoilPinDef))) {
		return false;
	}

	g_coilCount = count;

	LL_GPIO_InitTypeDef GPIO_InitStruct = { 0 };

	for (uint8_t i = 0; i < (sizeof(g_coilPins) / sizeof(CoilPinDef)); i++)
	{
		if (i < count)
		{
			// enable output pin

			GPIO_InitStruct.Pin = g_coilPins[i].gpioPin;
			GPIO_InitStruct.Mode = LL_GPIO_MODE_OUTPUT;
			GPIO_InitStruct.Speed = LL_GPIO_SPEED_FREQ_LOW;
			GPIO_InitStruct.OutputType = LL_GPIO_OUTPUT_PUSHPULL;
			GPIO_InitStruct.Pull = LL_GPIO_PULL_NO;
			LL_GPIO_Init(g_coilPins[i].gpioX, &GPIO_InitStruct);
			LL_GPIO_ResetOutputPin(g_coilPins[i].gpioX, g_coilPins[i].gpioPin);
		}
		else
		{
			// turn off unused pins
		}
	}

	return true;
}
