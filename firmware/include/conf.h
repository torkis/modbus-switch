/**
 * This file is part of the modbus-switch distribution (https://github.com/torkis/modbus-switch).
 * Copyright (c) 2019 Laszlo Torok.
 */

#ifndef __CONF_H_
#define __CONF_H_

#ifdef __cplusplus
extern "C" {
#endif

// UART settings

#define UART_BAUD_RATE	9600
#define UART_DATA_WIDTH LL_USART_DATAWIDTH_8B
#define UART_STOP_BITS	LL_USART_STOPBITS_1
#define UART_PARITY		LL_USART_PARITY_NONE

// Features

// Internal and External voltage & temperature measurement enabled
//#define ENABLE_MEASUREMENT
// Status LED enabled
//#define ENABLE_STATUS_LED

// Coil settings

#define COIL_0_GPIO 	GPIOF
#define COIL_0_PIN		LL_GPIO_PIN_0

#define COIL_1_GPIO 	GPIOF
#define COIL_1_PIN		LL_GPIO_PIN_1

#define COIL_2_GPIO 	GPIOA
#define COIL_2_PIN		LL_GPIO_PIN_0

#define COIL_3_GPIO 	GPIOA
#define COIL_3_PIN		LL_GPIO_PIN_1

#define COIL_4_GPIO 	GPIOA
#define COIL_4_PIN		LL_GPIO_PIN_2

#define COIL_5_GPIO 	GPIOA
#define COIL_5_PIN		LL_GPIO_PIN_5

#define COIL_6_GPIO 	GPIOA
#define COIL_6_PIN		LL_GPIO_PIN_4

#define COIL_7_GPIO 	GPIOA
#define COIL_7_PIN		LL_GPIO_PIN_3

// RS485 half duplex pin

#define RS485_DE_GPIO	GPIOB
#define RS485_DE_PIN	LL_GPIO_PIN_1

// OneWire pin

#define OW_GPIO			GPIOA
#define OW_PIN			LL_GPIO_PIN_7

// VIN measurement ADC pin

#define ADC_GPIO		GPIOA
#define ADC_PIN			LL_GPIO_PIN_6

// LED pin

#define LED_GPIO		GPIOA
#define LED_PIN			LL_GPIO_PIN_14

#ifdef __cplusplus
}
#endif

#endif /* __CONF_H_ */
