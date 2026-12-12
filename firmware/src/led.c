/**
 * This file is part of the modbus-switch distribution (https://github.com/torkis/modbus-switch).
 * Copyright (c) 2019 Laszlo Torok.
 */

#include "led.h"
#include "conf.h"
#include "main.h"

#define LED_DELAY	250

#ifdef ENABLE_STATUS_LED

/**
 * LED delay counter
 */
static uint32_t g_delay = 0;

/**
 * If true, the error state is on and the led is flashing.
 */
static bool g_errorState = false;

void ledInit()
{
	LL_GPIO_InitTypeDef GPIO_InitStruct = { 0 };
	GPIO_InitStruct.Pin = LED_PIN;
	GPIO_InitStruct.Mode = LL_GPIO_MODE_OUTPUT;
	GPIO_InitStruct.Speed = LL_GPIO_SPEED_FREQ_LOW;
	GPIO_InitStruct.OutputType = LL_GPIO_OUTPUT_PUSHPULL;
	GPIO_InitStruct.Pull = LL_GPIO_PULL_NO;
	LL_GPIO_Init(LED_GPIO, &GPIO_InitStruct);
	LL_GPIO_SetOutputPin(LED_GPIO, LED_PIN);
}

void ledShowActivity()
{
	if (!g_errorState && !g_delay)
	{
		g_delay = LED_DELAY;
		LL_GPIO_ResetOutputPin(LED_GPIO, LED_PIN);
	}
}

void ledTick()
{
	if (!g_delay)
	{
		return;
	}
	else if (g_delay > 1)
	{
		g_delay--;
	}
	else if (g_errorState)
	{
		LL_GPIO_TogglePin(LED_GPIO, LED_PIN);
		g_delay = LED_DELAY;
	}
	else
	{
		LL_GPIO_SetOutputPin(LED_GPIO, LED_PIN);
		g_delay = 0;
	}
}

void ledSetError(bool error)
{
	if (!error && g_errorState)
	{
		g_errorState = false;
		LL_GPIO_SetOutputPin(LED_GPIO, LED_PIN);
		g_delay = 0;
	}
	else if (error && !g_errorState)
	{
		g_errorState = true;
		LL_GPIO_ResetOutputPin(LED_GPIO, LED_PIN);
		g_delay = LED_DELAY;
	}
}

#else // !ENABLE_STATUS_LED

inline void ledInit()
{
}

inline void ledShowActivity()
{
}

inline void ledTick()
{
}

inline void ledSetError(bool error)
{
}

#endif
