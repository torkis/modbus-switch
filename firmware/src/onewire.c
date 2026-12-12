/**
 * This file is part of the modbus-switch distribution (https://github.com/torkis/modbus-switch).
 * Copyright (c) 2019 Laszlo Torok.
 */

#include "onewire.h"
#include "conf.h"

/**
 * @brief Set pin to input. Because we have external pullup resistor it will drive the pin to
 *   high level with floating.
 */
static inline void OW_set_input()
{
	LL_GPIO_SetPinMode(OW_GPIO, OW_PIN, LL_GPIO_MODE_INPUT);
}

/**
 * @brief Set pin to output and drive to low level.
 */
static inline void OW_set_output_low()
{
	LL_GPIO_ResetOutputPin(OW_GPIO, OW_PIN);
	LL_GPIO_SetPinMode(OW_GPIO, OW_PIN, LL_GPIO_MODE_OUTPUT);
}

/**
 * @brief Read the input pin.
 */
static inline uint32_t OW_read_pin()
{
	return LL_GPIO_IsInputPinSet(OW_GPIO, OW_PIN);
}

/**
 * @brief Delay usec with timer.
 */
static inline void OW_delay(uint32_t us)
{
	LL_TIM_SetCounter(TIM16, 0);
	while (LL_TIM_GetCounter(TIM16) < us);
}

/**
  * @brief TIM16 Initialization Function
  * @param None
  * @retval None
  */
static void MX_TIM16_Init(void)
{
	LL_APB1_GRP2_EnableClock(LL_APB1_GRP2_PERIPH_TIM16);

	LL_TIM_InitTypeDef TIM_InitStruct = { 0 };
	TIM_InitStruct.Prescaler = 24 - 1;	// 1usec
	TIM_InitStruct.CounterMode = LL_TIM_COUNTERMODE_UP;
	TIM_InitStruct.ClockDivision = LL_TIM_CLOCKDIVISION_DIV1;
	TIM_InitStruct.Autoreload = 10000U;
	LL_TIM_Init(TIM16, &TIM_InitStruct);
	LL_TIM_DisableARRPreload(TIM16);
}

void OW_init()
{
	MX_TIM16_Init();

	// Initialize GPIO pin
	LL_GPIO_SetPinSpeed(OW_GPIO, OW_PIN, LL_GPIO_SPEED_FREQ_HIGH);
	LL_GPIO_SetPinPull(OW_GPIO, OW_PIN, LL_GPIO_PULL_NO);
	LL_GPIO_SetPinOutputType(OW_GPIO, OW_PIN, LL_GPIO_OUTPUT_OPENDRAIN);
}

void OW_enable()
{
	LL_TIM_EnableCounter(TIM16);
	OW_set_output_low();
}

void OW_disable()
{
	LL_TIM_DisableCounter(TIM16);
	OW_set_input();
}

bool OW_reset(void)
{
	// reset: set low to 480us, check presence after 100us and wait 400us
	OW_set_output_low();
	OW_delay(480);
	OW_set_input();
	OW_delay(100);
	uint8_t r = OW_read_pin();
	OW_delay(400);
	return !r; // 0 if presence found
}

void OW_write_bit(uint8_t v)
{
	// write slot is min 60us wide

	if (v)
	{
		// write 1: set low for 5us and 60us floating high
		OW_set_output_low();
		OW_delay(5);
		OW_set_input();
		OW_delay(60);
	}
	else
	{
		// write 0: set low for 60us and 5us floating high
		OW_set_output_low();
		OW_delay(60);
		OW_set_input();
		OW_delay(5);
	}
}

uint8_t OW_read_bit()
{
	// read slot: >1us low and read at 20us, floating high to 60us

	OW_set_output_low();
	OW_delay(2);
	OW_set_input();
	OW_delay(18);
	uint8_t r = OW_read_pin();	// 0 if input is low
	OW_delay(40);
	return r;
}

//
// Write a byte. The writing code uses the active drivers to raise the
// pin high, if you need power after the write (e.g. DS18S20 in
// parasite power mode) then set 'power' to 1, otherwise the pin will
// go tri-state at the end of the write to avoid heating in a short or
// other mishap.
//
void OW_write(uint8_t v)
{
	uint8_t bitMask;

	for (bitMask = 0x01; bitMask; bitMask <<= 1)
	{
		OW_write_bit(v & bitMask);
	}
}

//
// Read a byte
//
uint8_t OW_read()
{
	uint8_t bitMask;
	uint8_t r = 0;

	for (bitMask = 0x01; bitMask; bitMask <<= 1)
	{
		if (OW_read_bit())
			r |= bitMask;
	}
	return r;
}
