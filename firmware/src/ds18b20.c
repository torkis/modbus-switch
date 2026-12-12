/**
 * This file is part of the modbus-switch distribution (https://github.com/torkis/modbus-switch).
 * Copyright (c) 2019 Laszlo Torok.
 */

#include "main.h"
#include "onewire.h"

#define CMD_SKIP_ROM			0xCC
#define CMD_WRITE_SCRATCHPAD	0x4E
#define CMD_READ_SCRATCHPAD		0xBE
#define CMD_CONVERT_TEMP		0x44

static bool g_dsHasDevice = false;
static int16_t g_dsTemp = -1;

bool dsInit()
{
	__disable_irq();

	OW_init();
	OW_enable();

	g_dsHasDevice = OW_reset();

	OW_disable();

	__enable_irq();

	return g_dsHasDevice;
}

bool dsStart()
{
	if (!g_dsHasDevice)
	{
		return g_dsHasDevice;
	}

	__disable_irq();

	OW_enable();

	bool result = OW_reset();
	if (result)
	{
		OW_write(CMD_SKIP_ROM);
		OW_write(CMD_CONVERT_TEMP);
	}
	else
	{
		OW_disable();
	}

	__enable_irq();

	return result;
}

void dsFinish()
{
	if (!g_dsHasDevice)
	{
		return;
	}

	__disable_irq();

	// wait for finished
	uint32_t timeout = 12500;	// read slot min 60us, so 750msec is 12500 read slot
	while (!OW_read_bit() && --timeout > 0);

	if (timeout > 0 && OW_reset())
	{
		OW_write(CMD_SKIP_ROM);
		OW_write(CMD_READ_SCRATCHPAD);

		uint8_t data[9];
		for (int i = 0; i < 9; i++)
		{
			data[i] = OW_read();
		}

		g_dsTemp = (((int16_t)data[1] * 256) + (int16_t)data[0]) * 6.25f;
	}

	OW_disable();

	__enable_irq();
}

int16_t dsGetTemp()
{
	return g_dsTemp;
}
