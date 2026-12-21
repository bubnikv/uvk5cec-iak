#pragma once
// Host test hooks: every register access and delay is logged.
#include <stdint.h>
#include <stdbool.h>
typedef struct { uint32_t DATA; uint32_t DIR; } host_bank_t;
extern host_bank_t host_gpioa;
extern uint32_t host_ie, host_od;
volatile host_bank_t *host_gpioa_access(void);
volatile uint32_t *host_reg(volatile uint32_t *r, const char *name);
void host_log_bit(const char *op, volatile uint32_t *reg, uint8_t bit);
