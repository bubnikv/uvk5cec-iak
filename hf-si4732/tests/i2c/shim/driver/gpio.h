#include "hostlog.h"
enum { GPIOA_PIN_I2C_SCL = 10, GPIOA_PIN_I2C_SDA = 11 };
static inline void GPIO_ClearBit(volatile uint32_t *pReg, uint8_t Bit) { host_log_bit("clr", pReg, Bit); *pReg &= ~(1U << Bit); }
static inline uint8_t GPIO_CheckBit(volatile uint32_t *pReg, uint8_t Bit) { host_log_bit("chk", pReg, Bit); return (*pReg >> Bit) & 1U; }
static inline void GPIO_SetBit(volatile uint32_t *pReg, uint8_t Bit) { host_log_bit("set", pReg, Bit); *pReg |= 1U << Bit; }
