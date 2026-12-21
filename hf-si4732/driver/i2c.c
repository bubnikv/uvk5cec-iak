/* Copyright 2023 Dual Tachyon
 * https://github.com/DualTachyon
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *     http://www.apache.org/licenses/LICENSE-2.0
 *
 *     Unless required by applicable law or agreed to in writing, software
 *     distributed under the License is distributed on an "AS IS" BASIS,
 *     WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 *     See the License for the specific language governing permissions and
 *     limitations under the License.
 */

#include "bsp/dp32g030/gpio.h"
#include "bsp/dp32g030/portcon.h"
#include "driver/gpio.h"
#include "driver/i2c.h"
#include "driver/systick.h"

// Set or clear one I2C pin, then wait 1 us. Every pin change below goes through
// here, so the bit-banging code is a call per change instead of an inlined
// read-modify-write plus a delay call (saves flash; the pin sequence is unchanged).
static void __attribute__((noinline)) I2C_SetPin(uint8_t Pin, bool bHigh)
{
	if (bHigh) {
		GPIO_SetBit(&GPIOA->DATA, Pin);
	} else {
		GPIO_ClearBit(&GPIOA->DATA, Pin);
	}
	SYSTICK_DelayUs(1);
}

// SDA as input, to read data or an ACK from the device.
static void I2C_SdaInput(void)
{
	PORTCON_PORTA_IE |= PORTCON_PORTA_IE_A11_BITS_ENABLE;
	PORTCON_PORTA_OD &= ~PORTCON_PORTA_OD_A11_MASK;
	GPIOA->DIR &= ~GPIO_DIR_11_MASK;
}

// SDA back to output.
static void I2C_SdaOutput(void)
{
	PORTCON_PORTA_IE &= ~PORTCON_PORTA_IE_A11_MASK;
	PORTCON_PORTA_OD |= PORTCON_PORTA_OD_A11_BITS_ENABLE;
	GPIOA->DIR |= GPIO_DIR_11_BITS_OUTPUT;
}

void I2C_Start(void)
{
	I2C_SetPin(GPIOA_PIN_I2C_SDA, true);
	I2C_SetPin(GPIOA_PIN_I2C_SCL, true);
	I2C_SetPin(GPIOA_PIN_I2C_SDA, false);
	I2C_SetPin(GPIOA_PIN_I2C_SCL, false);
}

void I2C_Stop(void)
{
	I2C_SetPin(GPIOA_PIN_I2C_SDA, false);
	I2C_SetPin(GPIOA_PIN_I2C_SCL, false);
	I2C_SetPin(GPIOA_PIN_I2C_SCL, true);
	I2C_SetPin(GPIOA_PIN_I2C_SDA, true);
}

uint8_t I2C_Read(bool bFinal)
{
	uint8_t i, Data;

	I2C_SdaInput();

	Data = 0;
	for (i = 0; i < 8; i++) {
		I2C_SetPin(GPIOA_PIN_I2C_SCL, false);
		I2C_SetPin(GPIOA_PIN_I2C_SCL, true);
		Data <<= 1;
		SYSTICK_DelayUs(1);
		if (GPIO_CheckBit(&GPIOA->DATA, GPIOA_PIN_I2C_SDA)) {
			Data |= 1U;
		}
		I2C_SetPin(GPIOA_PIN_I2C_SCL, false);
	}

	I2C_SdaOutput();
	I2C_SetPin(GPIOA_PIN_I2C_SCL, false);
	I2C_SetPin(GPIOA_PIN_I2C_SDA, bFinal);
	I2C_SetPin(GPIOA_PIN_I2C_SCL, true);
	I2C_SetPin(GPIOA_PIN_I2C_SCL, false);

	return Data;
}

int I2C_Write(uint8_t Data)
{
	uint8_t i;
	int ret = -1;

	I2C_SetPin(GPIOA_PIN_I2C_SCL, false);
	for (i = 0; i < 8; i++) {
		I2C_SetPin(GPIOA_PIN_I2C_SDA, Data & 0x80);
		Data <<= 1;
		I2C_SetPin(GPIOA_PIN_I2C_SCL, true);
		I2C_SetPin(GPIOA_PIN_I2C_SCL, false);
	}

	I2C_SdaInput();
	I2C_SetPin(GPIOA_PIN_I2C_SDA, true);
	I2C_SetPin(GPIOA_PIN_I2C_SCL, true);

	for (i = 0; i < 255; i++) {
		if (GPIO_CheckBit(&GPIOA->DATA, GPIOA_PIN_I2C_SDA) == 0) {
			ret = 0;
			break;
		}
	}

	I2C_SetPin(GPIOA_PIN_I2C_SCL, false);
	I2C_SdaOutput();
	GPIO_SetBit(&GPIOA->DATA, GPIOA_PIN_I2C_SDA);

	return ret;
}

int I2C_ReadBuffer(void *pBuffer, uint8_t Size)
{
	uint8_t *pData = (uint8_t *)pBuffer;
	uint8_t i;

	if (Size == 1) {
		*pData = I2C_Read(true);
		return 1;
	}

	for (i = 0; i < Size - 1; i++) {
		SYSTICK_DelayUs(1);
		pData[i] = I2C_Read(false);
	}

	SYSTICK_DelayUs(1);
	pData[i++] = I2C_Read(true);

	return Size;
}

int I2C_WriteBuffer(const void *pBuffer, uint8_t Size)
{
	const uint8_t *pData = (const uint8_t *)pBuffer;
	uint8_t i;

	for (i = 0; i < Size; i++) {
		if (I2C_Write(*pData++) < 0) {
			return -1;
		}
	}

	return 0;
}

