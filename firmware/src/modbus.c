/**
 * This file is part of the modbus-switch distribution (https://github.com/torkis/modbus-switch).
 * Copyright (c) 2019 Laszlo Torok.
 */

#include "main.h"
#include "mb.h"
#include "conf.h"
#include "coils.h"
#include "modbus.h"
#include "led.h"
#include "stmsensors.h"
#include "ds18b20.h"

#define HOLDINGREG_SLAVEID		1	// slaveid register, 8bit 1-247

#define INPUTREG_INTERNAL_TEMP	1	// Internal temperature
#define INPUTREG_VDDA			2	// VDDA
#define INPUTREG_EXTERNAL_TEMP	3	// External temperature
#define INPUTREG_VIN			4	// Device VIN

/** Current slave id. */
uint8_t g_slaveId = 0;

#define FLASH_ER_PRG_TIMEOUT         ((uint32_t)0x000B0000)

/**
  * @brief TIM3 Initialization Function
  * @param None
  * @retval None
  */
static void MX_TIM3_Init()
{
	/* Peripheral clock enable */
	LL_APB1_GRP1_EnableClock(LL_APB1_GRP1_PERIPH_TIM3);

	/* TIM3 interrupt Init */
	NVIC_SetPriority(TIM3_IRQn, 0);
	NVIC_EnableIRQ(TIM3_IRQn);
}

/**
 * @brief USART1 Initialization Function
 * @param None
 * @retval None
 */
static void MX_USART1_UART_Init()
{
	LL_USART_InitTypeDef USART_InitStruct = { 0 };
	LL_GPIO_InitTypeDef GPIO_InitStruct = { 0 };

	/* Peripheral clock enable */
	LL_APB1_GRP2_EnableClock(LL_APB1_GRP2_PERIPH_USART1);
	LL_AHB1_GRP1_EnableClock(LL_AHB1_GRP1_PERIPH_GPIOA);

	/**USART1 GPIO Configuration
	 PA9   ------> USART1_TX
	 PA10   ------> USART1_RX
	 */
	GPIO_InitStruct.Pin = LL_GPIO_PIN_9;
	GPIO_InitStruct.Mode = LL_GPIO_MODE_ALTERNATE;
	GPIO_InitStruct.Speed = LL_GPIO_SPEED_FREQ_HIGH;
	GPIO_InitStruct.OutputType = LL_GPIO_OUTPUT_PUSHPULL;
	GPIO_InitStruct.Pull = LL_GPIO_PULL_NO;
	GPIO_InitStruct.Alternate = LL_GPIO_AF_1;
	LL_GPIO_Init(GPIOA, &GPIO_InitStruct);

	GPIO_InitStruct.Pin = LL_GPIO_PIN_10;
	GPIO_InitStruct.Mode = LL_GPIO_MODE_ALTERNATE;
	GPIO_InitStruct.Speed = LL_GPIO_SPEED_FREQ_HIGH;
	GPIO_InitStruct.OutputType = LL_GPIO_OUTPUT_PUSHPULL;
	GPIO_InitStruct.Pull = LL_GPIO_PULL_NO;
	GPIO_InitStruct.Alternate = LL_GPIO_AF_1;
	LL_GPIO_Init(GPIOA, &GPIO_InitStruct);

	/* USART1 interrupt Init */
	NVIC_SetPriority(USART1_IRQn, 0);
	NVIC_EnableIRQ(USART1_IRQn);

	USART_InitStruct.BaudRate = UART_BAUD_RATE;
	USART_InitStruct.DataWidth = UART_DATA_WIDTH;
	USART_InitStruct.StopBits = UART_STOP_BITS;
	USART_InitStruct.Parity = UART_PARITY;
	USART_InitStruct.TransferDirection = LL_USART_DIRECTION_TX_RX;
	USART_InitStruct.HardwareFlowControl = LL_USART_HWCONTROL_NONE;
	USART_InitStruct.OverSampling = LL_USART_OVERSAMPLING_16;
	LL_USART_Init(USART1, &USART_InitStruct);
	LL_USART_DisableIT_CTS(USART1);
	LL_USART_DisableIT_ERROR(USART1);

	LL_USART_ConfigAsyncMode(USART1);
	LL_USART_Enable(USART1);
}

static void GPIO_RS485_Init()
{
	LL_GPIO_InitTypeDef GPIO_InitStruct = { 0 };
	GPIO_InitStruct.Pin = RS485_DE_PIN;
	GPIO_InitStruct.Mode = LL_GPIO_MODE_OUTPUT;
	GPIO_InitStruct.Speed = LL_GPIO_SPEED_FREQ_HIGH;
	GPIO_InitStruct.OutputType = LL_GPIO_OUTPUT_PUSHPULL;
	GPIO_InitStruct.Pull = LL_GPIO_PULL_NO;
	LL_GPIO_Init(RS485_DE_GPIO, &GPIO_InitStruct);

	LL_GPIO_ResetOutputPin(RS485_DE_GPIO, RS485_DE_PIN);
}

/**
 * @brief Waiting for flash operation completed
 * @param timeout Timeout value
 * @return true if succeeded
 */
static bool FLASH_WaitForLastOperation(uint32_t timeout)
{
	while ((FLASH->SR & FLASH_SR_BSY) == FLASH_SR_BSY && timeout > 0)
	{
		timeout--;
	}

	return timeout > 0;
}

/**
 * @brief  This function prepares the option byte to be erased or programmed.
 *         It first checks no flash operation is on going,
 *         then unlocks both the flash and the option byte if it is locked.
 *         The flash must be unlocked to unlock the option bytes.
 * @param  None
 * @retval None
 */
static bool OB_Unlock(void)
{
	if (!FLASH_WaitForLastOperation(FLASH_ER_PRG_TIMEOUT))
	{
		return false;
	}

	if (READ_BIT(FLASH->CR, FLASH_CR_LOCK) != RESET)
	{
		WRITE_REG(FLASH->KEYR, FLASH_KEY1);
		WRITE_REG(FLASH->KEYR, FLASH_KEY2);
	}
	if (READ_BIT(FLASH->CR, FLASH_CR_OPTWRE) == RESET)
	{
		WRITE_REG(FLASH->OPTKEYR, FLASH_OPTKEY1);
		WRITE_REG(FLASH->OPTKEYR, FLASH_OPTKEY2);
	}

	return FLASH_WaitForLastOperation(FLASH_ER_PRG_TIMEOUT);
}

/**
 * @brief  Writes the DATA0 option byte (the slave ID).
 *         The option bytes can only be erased together, so the erase is
 *         followed by writing back the read protection level (RDP), the
 *         USER and DATA1 bytes; otherwise the erased RDP (0xFF) would turn
 *         on level 1 read protection at the next option byte reload.
 *         The new value is loaded at the next power-up.
 * @param  data is the byte to program
 * @retval true if succeeded
 */
static bool OB_WriteData0(uint8_t data)
{
	/* keep level 1 if it is already set, never write level 2 */
	uint16_t rdp = (FLASH->OBR & (FLASH_OBR_RDPRT1 | FLASH_OBR_RDPRT2)) ? 0xBB : 0xAA;
	uint16_t user = OB->USER & 0xFF;
	uint16_t data1 = OB->DATA1 & 0xFF;
	bool ok;

	SET_BIT(FLASH->CR, FLASH_CR_OPTER);
	SET_BIT(FLASH->CR, FLASH_CR_STRT);
	ok = FLASH_WaitForLastOperation(FLASH_ER_PRG_TIMEOUT);
	CLEAR_BIT(FLASH->CR, FLASH_CR_OPTER);

	if (ok)
	{
		SET_BIT(FLASH->CR, FLASH_CR_OPTPG);

		OB->RDP = rdp;
		ok = FLASH_WaitForLastOperation(FLASH_ER_PRG_TIMEOUT);

		if (ok)
		{
			OB->USER = user;
			ok = FLASH_WaitForLastOperation(FLASH_ER_PRG_TIMEOUT);
		}
		if (ok)
		{
			OB->DATA1 = data1;
			ok = FLASH_WaitForLastOperation(FLASH_ER_PRG_TIMEOUT);
		}
		if (ok)
		{
			OB->DATA0 = data;
			ok = FLASH_WaitForLastOperation(FLASH_ER_PRG_TIMEOUT);
		}

		CLEAR_BIT(FLASH->CR, FLASH_CR_OPTPG);
	}

	CLEAR_BIT(FLASH->CR, FLASH_CR_OPTWRE);
	SET_BIT(FLASH->CR, FLASH_CR_LOCK);

	return ok;
}

/**
 * Load slaveId from flash or initialize it to the first address.
 */
static void initSlaveId() {

	g_slaveId = OB->DATA0;

	// set minimum id if not valid id returned
	if (g_slaveId < MB_ADDRESS_MIN || g_slaveId > MB_ADDRESS_MAX) {
		g_slaveId = MB_ADDRESS_MIN;
	}
}

/**
 * Sets the slaveId, store in the flash and reinitialize modbus subsystem.
 * @param currentSlaveId The current modbus slave id.
 * @param newSlaveId The modbus new slave id.
 * @return true if succeeded.
 */
static bool setSlaveId(uint8_t currentSlaveId, uint8_t newSlaveId) {
	if (currentSlaveId != g_slaveId || newSlaveId == g_slaveId) {
		return false;
	}

	if (newSlaveId < MB_ADDRESS_MIN || newSlaveId > MB_ADDRESS_MAX) {
		return false;
	}

	// save in memory and flash
	g_slaveId = newSlaveId;

	if (OB_Unlock())
	{
		OB_WriteData0(g_slaveId);
	}

	// reinitialize modbus

	eMBDisable();
	eMBClose();

	eMBInit(MB_RTU, g_slaveId, 0, UART_BAUD_RATE, MB_PAR_NONE);
	eMBEnable();

	eMBSetSlaveID(g_slaveId, TRUE, 0, 0);

	return true;
}

bool initModbus() {

	MX_USART1_UART_Init();
	MX_TIM3_Init();
	GPIO_RS485_Init();

	initCoils(8);

	if (g_slaveId == 0) {
		initSlaveId();
	}

	eMBInit(MB_RTU, g_slaveId, 0, UART_BAUD_RATE, MB_PAR_NONE);
	eMBEnable();

	eMBSetSlaveID(g_slaveId, TRUE, 0, 0);

	return true;
}

/*! \ingroup modbus_registers
 * \brief Callback function used if a <em>Coil Register</em> value is
 *   read or written by the protocol stack. If you are going to use
 *   this function you might use the functions xMBUtilSetBits(  ) and
 *   xMBUtilGetBits(  ) for working with bitfields.
 *
 * \param pucRegBuffer The bits are packed in bytes where the first coil
 *   starting at address \c usAddress is stored in the LSB of the
 *   first byte in the buffer <code>pucRegBuffer</code>.
 *   If the buffer should be written by the callback function unused
 *   coil values (I.e. if not a multiple of eight coils is used) should be set
 *   to zero.
 * \param usAddress The first coil number.
 * \param usNCoils Number of coil values requested.
 * \param eMode If eMBRegisterMode::MB_REG_WRITE the application values should
 *   be updated from the values supplied in the buffer \c pucRegBuffer.
 *   If eMBRegisterMode::MB_REG_READ the application should store the current
 *   values in the buffer \c pucRegBuffer.
 *
 * \return The function must return one of the following error codes:
 *   - eMBErrorCode::MB_ENOERR If no error occurred. In this case a normal
 *       Modbus response is sent.
 *   - eMBErrorCode::MB_ENOREG If the application does not map an coils
 *       within the requested address range. In this case a
 *       <b>ILLEGAL DATA ADDRESS</b> is sent as a response.
 *   - eMBErrorCode::MB_ETIMEDOUT If the requested register block is
 *       currently not available and the application dependent response
 *       timeout would be violated. In this case a <b>SLAVE DEVICE BUSY</b>
 *       exception is sent as a response.
 *   - eMBErrorCode::MB_EIO If an unrecoverable error occurred. In this case
 *       a <b>SLAVE DEVICE FAILURE</b> exception is sent as a response.
 */
eMBErrorCode eMBRegCoilsCB(UCHAR *pucRegBuffer, USHORT usAddress,
		USHORT usNCoils, eMBRegisterMode eMode) {

	// in freemodbus the address is starting from 1
	if (usAddress < 1 || usNCoils < 1) {
		return MB_ENOREG;
	}

	USHORT start = usAddress - 1;

	if ((ULONG) start + usNCoils > getCoilCount()) {
		return MB_ENOREG;
	}

	ledShowActivity();

	// coil i is bit (i % 8) of byte (i / 8), LSB first
	for (USHORT i = 0; i < usNCoils; i++) {
		UCHAR *pByte = pucRegBuffer + (i / 8);
		UCHAR mask = (UCHAR) (1 << (i % 8));

		if (eMode == MB_REG_READ) {
			if (i % 8 == 0) {
				*pByte = 0;
			}
			if (getCoilState(start + i)) {
				*pByte |= mask;
			}
		} else {
			setCoilState(start + i, (*pByte & mask) != 0);
		}
	}

	return MB_ENOERR;
}

/*! \ingroup modbus_registers
 * \brief Callback function used if a <em>Holding Register</em> value is
 *   read or written by the protocol stack. The starting register address
 *   is given by \c usAddress and the last register is given by
 *   <tt>usAddress + usNRegs - 1</tt>.
 *
 * \param pucRegBuffer If the application registers values should be updated the
 *   buffer points to the new registers values. If the protocol stack needs
 *   to now the current values the callback function should write them into
 *   this buffer.
 * \param usAddress The starting address of the register.
 * \param usNRegs Number of registers to read or write.
 * \param eMode If eMBRegisterMode::MB_REG_WRITE the application register
 *   values should be updated from the values in the buffer. For example
 *   this would be the case when the Modbus master has issued an
 *   <b>WRITE SINGLE REGISTER</b> command.
 *   If the value eMBRegisterMode::MB_REG_READ the application should copy
 *   the current values into the buffer \c pucRegBuffer.
 *
 * \return The function must return one of the following error codes:
 *   - eMBErrorCode::MB_ENOERR If no error occurred. In this case a normal
 *       Modbus response is sent.
 *   - eMBErrorCode::MB_ENOREG If the application can not supply values
 *       for registers within this range. In this case a
 *       <b>ILLEGAL DATA ADDRESS</b> exception frame is sent as a response.
 *   - eMBErrorCode::MB_ETIMEDOUT If the requested register block is
 *       currently not available and the application dependent response
 *       timeout would be violated. In this case a <b>SLAVE DEVICE BUSY</b>
 *       exception is sent as a response.
 *   - eMBErrorCode::MB_EIO If an unrecoverable error occurred. In this case
 *       a <b>SLAVE DEVICE FAILURE</b> exception is sent as a response.
 */
eMBErrorCode eMBRegHoldingCB(UCHAR *pucRegBuffer, USHORT usAddress,
		USHORT usNRegs, eMBRegisterMode eMode) {

	ledShowActivity();

	while (usNRegs-- > 0)
	{
		switch (usAddress)
		{
			case HOLDINGREG_SLAVEID:
				if (eMode == MB_REG_WRITE) {
					if (!setSlaveId(*pucRegBuffer, *(pucRegBuffer + 1)))
					{
						return MB_ENOREG;
					}
				} else {
					*pucRegBuffer = 0;
					*(pucRegBuffer + 1) = g_slaveId;
				}
				break;
			default:
				return MB_ENOREG;
		}

		pucRegBuffer += 2;
		usAddress++;
	}

	return MB_ENOERR;
}

/*! \ingroup modbus_registers
 * \brief Callback function used if the value of a <em>Input Register</em>
 *   is required by the protocol stack. The starting register address is given
 *   by \c usAddress and the last register is given by <tt>usAddress +
 *   usNRegs - 1</tt>.
 *
 * \param pucRegBuffer A buffer where the callback function should write
 *   the current value of the modbus registers to.
 * \param usAddress The starting address of the register. Input registers
 *   are in the range 1 - 65535.
 * \param usNRegs Number of registers the callback function must supply.
 *
 * \return The function must return one of the following error codes:
 *   - eMBErrorCode::MB_ENOERR If no error occurred. In this case a normal
 *       Modbus response is sent.
 *   - eMBErrorCode::MB_ENOREG If the application can not supply values
 *       for registers within this range. In this case a
 *       <b>ILLEGAL DATA ADDRESS</b> exception frame is sent as a response.
 *   - eMBErrorCode::MB_ETIMEDOUT If the requested register block is
 *       currently not available and the application dependent response
 *       timeout would be violated. In this case a <b>SLAVE DEVICE BUSY</b>
 *       exception is sent as a response.
 *   - eMBErrorCode::MB_EIO If an unrecoverable error occurred. In this case
 *       a <b>SLAVE DEVICE FAILURE</b> exception is sent as a response.
 */
eMBErrorCode eMBRegInputCB(UCHAR *pucRegBuffer, USHORT usAddress, USHORT usNRegs) {

	ledShowActivity();

	while (usNRegs-- > 0)
	{
		int16_t val;

		switch (usAddress)
		{
			case INPUTREG_INTERNAL_TEMP:
				val = sensorsGetTemp();
				break;
			case INPUTREG_VDDA:
				val = sensorsGetVdda();
				break;
			case INPUTREG_EXTERNAL_TEMP:
				val = dsGetTemp();
				break;
			case INPUTREG_VIN:
				val = sensorsGetVin();
				break;
			default:
				return MB_ENOREG;
		}

		*pucRegBuffer++ = val >> 8;
		*pucRegBuffer++ = val & 0xFF;
		usAddress++;
	}

	return MB_ENOERR;
}
