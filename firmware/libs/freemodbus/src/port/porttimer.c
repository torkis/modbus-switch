
#include "port.h"
#include "main.h"

#include "mb.h"
#include "mbport.h"

BOOL xMBPortTimersInit(USHORT usTim1Timerout50us)
{
	LL_TIM_InitTypeDef TIM_InitStruct = {0};
	TIM_InitStruct.Prescaler = 1199;	// (24MHz/4=0.166667us * 300) - 1 = 50us
	TIM_InitStruct.CounterMode = LL_TIM_COUNTERMODE_UP;
	TIM_InitStruct.Autoreload = usTim1Timerout50us - 1;
	TIM_InitStruct.ClockDivision = LL_TIM_CLOCKDIVISION_DIV1;
	LL_TIM_Init(TIM3, &TIM_InitStruct);
	LL_TIM_EnableARRPreload(TIM3);
	LL_TIM_SetClockSource(TIM3, LL_TIM_CLOCKSOURCE_INTERNAL);
	LL_TIM_SetTriggerOutput(TIM3, LL_TIM_TRGO_RESET);
	LL_TIM_DisableMasterSlaveMode(TIM3);
	LL_TIM_OC_DisableFast(TIM3, LL_TIM_CHANNEL_CH1);

	return TRUE;
}

void vMBPortTimersEnable()
{
	LL_TIM_ClearFlag_UPDATE(TIM3);
	LL_TIM_EnableIT_UPDATE(TIM3);
	LL_TIM_SetCounter(TIM3, 0);
	LL_TIM_EnableCounter(TIM3);
}

void vMBPortTimersDisable()
{
	LL_TIM_DisableCounter(TIM3);
	LL_TIM_DisableIT_UPDATE(TIM3);
	LL_TIM_ClearFlag_UPDATE(TIM3);
}
