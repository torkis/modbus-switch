
#include "port.h"
#include "mb.h"
#include "mbport.h"
#include "conf.h"

#include "stm32f0xx_ll_usart.h"
#include "stm32f0xx_ll_gpio.h"

/* ----------------------- Start implementation -----------------------------*/
void vMBPortSerialEnable(BOOL xRxEnable, BOOL xTxEnable)
{
	if (xRxEnable)
	{
		LL_USART_EnableIT_RXNE(USART1);
	}
	else
	{
		LL_USART_DisableIT_RXNE(USART1);
	}

	if (xTxEnable)
	{
    	// Half duplex rs485 interface DE set high
    	LL_GPIO_SetOutputPin(RS485_DE_GPIO, RS485_DE_PIN);

		LL_USART_EnableIT_TXE(USART1);
		LL_USART_EnableIT_TC(USART1);
	}
	else
	{
		LL_USART_DisableIT_TXE(USART1);
	}
}

BOOL xMBPortSerialInit(UCHAR ucPORT, ULONG ulBaudRate, UCHAR ucDataBits,
		eMBParity eParity)
{
	(void)ucPORT;
	(void)ulBaudRate;
	(void)ucDataBits;
	(void)eParity;

	return TRUE;
}

BOOL xMBPortSerialPutByte(CHAR ucByte)
{
	LL_USART_TransmitData8(USART1, ucByte);
	return TRUE;
}

BOOL xMBPortSerialGetByte(CHAR *pucByte)
{
	/* Return the byte in the UARTs receive buffer. This function is called
	 * by the protocol stack after pxMBFrameCBByteReceived( ) has been called.
	 */
	*pucByte = LL_USART_ReceiveData8(USART1);
	return TRUE;
}
