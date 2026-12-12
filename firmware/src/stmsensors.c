/**
 * This file is part of the modbus-switch distribution (https://github.com/torkis/modbus-switch).
 * Copyright (c) 2019 Laszlo Torok.
 */

#include "ds18b20.h"
#include "stmsensors.h"

#define ADC_TEMPSENSOR_DELAY_US 10
#define SAMPLES_COUNT	5
int16_t sampleBuffer[SAMPLES_COUNT * 3];	// CH6, Temp, Vref

int16_t g_temperature = 0;
int16_t g_vdda = 0;
int16_t g_vin = 0;

/**
  * Enable DMA controller clock
  */
static void MX_DMA_Init(void)
{
	/* Init with LL driver */
	/* DMA controller clock enable */
	LL_AHB1_GRP1_EnableClock(LL_AHB1_GRP1_PERIPH_DMA1);

	/* DMA interrupt init */
	/* DMA1_Channel1_IRQn interrupt configuration */
	NVIC_SetPriority(DMA1_Channel1_IRQn, 0);
	NVIC_EnableIRQ(DMA1_Channel1_IRQn);
}

/**
  * @brief ADC Initialization Function
  * @param None
  * @retval None
  */
static void MX_ADC_Init(void)
{
	/* Peripheral clock enable */
	LL_APB1_GRP2_EnableClock(LL_APB1_GRP2_PERIPH_ADC1);

	/* ADC1 interrupt Init */
	NVIC_SetPriority(ADC1_IRQn, 0);
	NVIC_EnableIRQ(ADC1_IRQn);

	// Sets to disable first
	LL_ADC_Disable(ADC1);

	/* Configure the global features of the ADC (Clock, Resolution, Data Alignment and number of conversion) */
	LL_ADC_InitTypeDef ADC_InitStruct = { 0 };
	ADC_InitStruct.Clock = LL_ADC_CLOCK_ASYNC;
	ADC_InitStruct.Resolution = LL_ADC_RESOLUTION_12B;
	ADC_InitStruct.DataAlignment = LL_ADC_DATA_ALIGN_RIGHT;
	ADC_InitStruct.LowPowerMode = LL_ADC_LP_MODE_NONE;
	LL_ADC_Init(ADC1, &ADC_InitStruct);

	LL_ADC_REG_InitTypeDef ADC_REG_InitStruct = { 0 };
	ADC_REG_InitStruct.TriggerSource = LL_ADC_REG_TRIG_SOFTWARE;
	ADC_REG_InitStruct.SequencerDiscont = LL_ADC_REG_SEQ_DISCONT_DISABLE;
	ADC_REG_InitStruct.ContinuousMode = LL_ADC_REG_CONV_CONTINUOUS;
	ADC_REG_InitStruct.DMATransfer = LL_ADC_REG_DMA_TRANSFER_NONE;
	ADC_REG_InitStruct.Overrun = LL_ADC_REG_OVR_DATA_OVERWRITTEN;
	LL_ADC_REG_Init(ADC1, &ADC_REG_InitStruct);

	// Calibration
	LL_ADC_StartCalibration(ADC1);
	while (LL_ADC_IsCalibrationOnGoing(ADC1));

	// Enable temp and vref measurement
	LL_ADC_REG_SetSequencerChannels(ADC1, LL_ADC_CHANNEL_6 | LL_ADC_CHANNEL_TEMPSENSOR | LL_ADC_CHANNEL_VREFINT);
	LL_ADC_REG_SetSequencerScanDirection(ADC1, LL_ADC_REG_SEQ_SCAN_DIR_FORWARD);
	LL_ADC_SetSamplingTimeCommonChannels(ADC1, LL_ADC_SAMPLINGTIME_239CYCLES_5);

	// Disable ADC1 interrupts
	LL_ADC_DisableIT_EOC(ADC1);
	LL_ADC_DisableIT_EOS(ADC1);

	// Enable ADC DMA
	LL_ADC_REG_SetDMATransfer(ADC1, LL_ADC_REG_DMA_TRANSFER_LIMITED);

	// Init DMA
	LL_DMA_InitTypeDef DMA_InitStruct = { 0 };
	DMA_InitStruct.Direction = LL_DMA_DIRECTION_PERIPH_TO_MEMORY;
	DMA_InitStruct.NbData = SAMPLES_COUNT * 3;	// (Ch6, Temp, Vref) * SAMPLES
	DMA_InitStruct.Mode = LL_DMA_MODE_NORMAL;
	DMA_InitStruct.Priority = LL_DMA_PRIORITY_LOW;
	DMA_InitStruct.PeriphOrM2MSrcAddress = LL_ADC_DMA_GetRegAddr(ADC1, LL_ADC_DMA_REG_REGULAR_DATA);
	DMA_InitStruct.PeriphOrM2MSrcDataSize = LL_DMA_PDATAALIGN_HALFWORD;
	DMA_InitStruct.PeriphOrM2MSrcIncMode = LL_DMA_PERIPH_NOINCREMENT;
	DMA_InitStruct.MemoryOrM2MDstAddress = (uint32_t)&sampleBuffer;
	DMA_InitStruct.MemoryOrM2MDstDataSize = LL_DMA_MDATAALIGN_HALFWORD;
	DMA_InitStruct.MemoryOrM2MDstIncMode = LL_DMA_MEMORY_INCREMENT;
	LL_DMA_Init(DMA1, LL_DMA_CHANNEL_1, &DMA_InitStruct);

	// Enable DMA and interrupts
	LL_DMA_EnableIT_TC(DMA1, LL_DMA_CHANNEL_1);
	LL_DMA_EnableChannel(DMA1, LL_DMA_CHANNEL_1);
}

void sensorsInit()
{
	LL_GPIO_InitTypeDef GPIO_InitStruct = { 0 };
	GPIO_InitStruct.Pin = LL_GPIO_PIN_6;
	GPIO_InitStruct.Mode = LL_GPIO_MODE_ANALOG;
	GPIO_InitStruct.Pull = LL_GPIO_PULL_NO;
	LL_GPIO_Init(GPIOA, &GPIO_InitStruct);

	MX_DMA_Init();
	MX_ADC_Init();
}

void sensorsStart()
{
	// Enable ADC
	LL_ADC_Enable(ADC1);
	while (!LL_ADC_IsActiveFlag_ADRDY(ADC1));

	// Clear ADC flags
	WRITE_REG(ADC1->ISR, LL_ADC_FLAG_OVR | LL_ADC_FLAG_EOC | LL_ADC_FLAG_EOS);

	// Set ADC DMA
	LL_DMA_SetDataLength(DMA1, LL_DMA_CHANNEL_1, SAMPLES_COUNT * 3);
	LL_DMA_EnableChannel(DMA1, LL_DMA_CHANNEL_1);

	LL_ADC_SetCommonPathInternalCh(__LL_ADC_COMMON_INSTANCE(ADC1), LL_ADC_PATH_INTERNAL_VREFINT | LL_ADC_PATH_INTERNAL_TEMPSENSOR);

    // Delay for temperature sensor stabilization time
	uint32_t wait = (ADC_TEMPSENSOR_DELAY_US * (SystemCoreClock / 1000000U));
	while (wait != 0U)
	{
		wait--;
	}

	// Start conversion
	LL_ADC_REG_StartConversion(ADC1);
}

void sensorsCompleted()
{
	__disable_irq();

	// Stop conversion, disable DMA and ADC
	LL_DMA_DisableChannel(DMA1, LL_DMA_CHANNEL_1);
	LL_ADC_REG_StopConversion(ADC1);
	LL_ADC_SetCommonPathInternalCh(__LL_ADC_COMMON_INSTANCE(ADC1), LL_ADC_PATH_INTERNAL_NONE);
	LL_ADC_Disable(ADC1);

	int32_t vin = 0;
	int32_t vref = 0;
	int32_t temp = 0;

	for (int i = 0; i < SAMPLES_COUNT * 3; i += 3)
	{
		vin  += sampleBuffer[i];
		temp += sampleBuffer[i + 1];
		vref += sampleBuffer[i + 2];
	}

	vin /= SAMPLES_COUNT;
	temp /= SAMPLES_COUNT;
	vref /= SAMPLES_COUNT;

	int32_t vdda = (*VREFINT_CAL_ADDR * 3300) / vref;
	int32_t temperature = ((temp * (*VREFINT_CAL_ADDR)) / vref) - (int32_t)*TEMPSENSOR_CAL1_ADDR;
	temperature *= (int32_t)(TEMPSENSOR_CAL2_TEMP - TEMPSENSOR_CAL1_TEMP) * 100;
	temperature /= (int32_t)*TEMPSENSOR_CAL2_ADDR - (int32_t)*TEMPSENSOR_CAL1_ADDR;
	temperature += TEMPSENSOR_CAL1_TEMP * 100;

	g_vin = (int16_t)vin;
	g_vdda = (int16_t)vdda;
	g_temperature = (int16_t)temperature;

	__enable_irq();
}

int16_t sensorsGetTemp()
{
	return g_temperature;
}

int16_t sensorsGetVdda()
{
	return g_vdda;
}

int16_t sensorsGetVin()
{
	return g_vin;
}
