/**
 * This file is part of the modbus-switch distribution (https://github.com/torkis/modbus-switch).
 * Copyright (c) 2019 Laszlo Torok.
 */

#include "main.h"
#include "mb.h"
#include "mbport.h"
#include "conf.h"
#include "modbus.h"
#include "stmsensors.h"
#include "ds18b20.h"
#include "led.h"

void SystemClock_Config();
static void initMeasurement();

/**
 * @brief  The application entry point.
 * @retval int
 */
int main(void)
{
	LL_APB1_GRP2_EnableClock(LL_APB1_GRP2_PERIPH_SYSCFG);
	LL_APB1_GRP1_EnableClock(LL_APB1_GRP1_PERIPH_PWR);
	LL_AHB1_GRP1_EnableClock(LL_AHB1_GRP1_PERIPH_GPIOF);
	LL_AHB1_GRP1_EnableClock(LL_AHB1_GRP1_PERIPH_GPIOA);
	LL_AHB1_GRP1_EnableClock(LL_AHB1_GRP1_PERIPH_GPIOB);

	SystemClock_Config();

#ifdef ENABLE_STATUS_LED
	ledInit();
#endif

#ifdef ENABLE_MEASUREMENT
	initMeasurement();
#endif

	// modbus initialization
	if (!initModbus())
	{
		ledSetError(true);
	}

	LL_SYSTICK_EnableIT();

	while (1)
	{
		eMBPoll();
	}
}

/**
 * @brief System Clock Configuration
 * @retval None
 */
void SystemClock_Config(void)
{
	LL_FLASH_SetLatency(LL_FLASH_LATENCY_0);
	LL_RCC_HSI_Enable();

	/* Wait till HSI is ready */
	while (LL_RCC_HSI_IsReady() != 1);

	LL_RCC_HSI_SetCalibTrimming(16);
	LL_RCC_HSI14_Enable();

	/* Wait till HSI14 is ready */
	while (LL_RCC_HSI14_IsReady() != 1);

	LL_RCC_HSI14_SetCalibTrimming(16);
	LL_RCC_PLL_ConfigDomain_SYS(LL_RCC_PLLSOURCE_HSI_DIV_2, LL_RCC_PLL_MUL_6);
	LL_RCC_PLL_Enable();

	/* Wait till PLL is ready */
	while(LL_RCC_PLL_IsReady() != 1);

	LL_RCC_SetAHBPrescaler(LL_RCC_SYSCLK_DIV_1);
	LL_RCC_SetAPB1Prescaler(LL_RCC_APB1_DIV_1);
	LL_RCC_SetSysClkSource(LL_RCC_SYS_CLKSOURCE_PLL);

	/* Wait till System clock is ready */
	while (LL_RCC_GetSysClkSource() != LL_RCC_SYS_CLKSOURCE_STATUS_PLL);

	LL_Init1msTick(24000000);
	LL_SYSTICK_SetClkSource(LL_SYSTICK_CLKSOURCE_HCLK);
	LL_SetSystemCoreClock(24000000);
	LL_RCC_HSI14_EnableADCControl();
	LL_RCC_SetUSARTClockSource(LL_RCC_USART1_CLKSOURCE_PCLK1);
}

/**
  * @brief Measurement initialization. It's enabling the TIM14 timer
  * @param None
  * @retval None
  */
static void initMeasurement(void)
{
	sensorsInit();
	dsInit();

	// enable measurement timer

	LL_APB1_GRP1_EnableClock(LL_APB1_GRP1_PERIPH_TIM14);

	/* TIM14 interrupt Init */
	NVIC_SetPriority(TIM14_IRQn, 0);
	NVIC_EnableIRQ(TIM14_IRQn);

	LL_TIM_InitTypeDef TIM_InitStruct = { 0 };
	TIM_InitStruct.Prescaler = 59999U;	// 16bit max, 10msec (24MHz/4 * 60000)
	TIM_InitStruct.CounterMode = LL_TIM_COUNTERMODE_UP;
	TIM_InitStruct.Autoreload = 60000U;		// 16bit max, 10min
	TIM_InitStruct.ClockDivision = LL_TIM_CLOCKDIVISION_DIV4;
	LL_TIM_Init(TIM14, &TIM_InitStruct);
	LL_TIM_EnableARRPreload(TIM14);

	LL_TIM_EnableIT_UPDATE(TIM14);
	LL_TIM_SetCounter(TIM14, 0);
	LL_TIM_EnableCounter(TIM14);
}

#ifdef  USE_FULL_ASSERT
/**
  * @brief  Reports the name of the source file and the source line number
  *         where the assert_param error has occurred.
  * @param  file: pointer to the source file name
  * @param  line: assert_param error line source number
  * @retval None
  */
void assert_failed(char *file, uint32_t line)
{ 
  /* USER CODE BEGIN 6 */
  /* User can add his own implementation to report the file name and line number,
     tex: printf("Wrong parameters value: file %s on line %d\r\n", file, line) */
  /* USER CODE END 6 */
}
#endif /* USE_FULL_ASSERT */
