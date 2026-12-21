// Differential test of driver/i2c.c: logs every register access and delay, with random SDA
// levels from the "device" at each delay. Usage: harness SEED COUNT
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "hostlog.h"
#include "driver/i2c.h"

host_bank_t host_gpioa;
uint32_t host_ie, host_od;
static uint32_t seed;
static uint32_t rnd(void) { seed = seed * 1103515245u + 12345u; return seed >> 8; }
static unsigned long events;
static uint32_t h = 2166136261u;
static int verbose;
static void mix(uint32_t v) { h = (h ^ v) * 16777619u; events++; }
static void ev(const char *s, uint32_t a, uint32_t b)
{
	while (*s) mix((uint8_t)*s++);
	mix(a); mix(b);
	if (verbose) printf("  %s %x %x\n", s, a, b);
}

volatile host_bank_t *host_gpioa_access(void) { return &host_gpioa; }
volatile uint32_t *host_reg(volatile uint32_t *r, const char *name) { ev(name, *r, 0); return r; }
void host_log_bit(const char *op, volatile uint32_t *reg, uint8_t bit)
{
	ev(op, reg == &host_gpioa.DATA ? 1 : reg == &host_gpioa.DIR ? 2 : 99, bit);
}
void SYSTICK_DelayUs(uint32_t Delay)
{
	ev("delay", Delay, 0);
	ev("state", host_gpioa.DATA, host_gpioa.DIR);
	ev("state2", host_ie, host_od);
	// the device drives SDA (bit 11) while it is an input
	if (rnd() & 1) host_gpioa.DATA ^= 1u << 11;
}

int main(int argc, char **argv)
{
	seed = strtoul(argv[1], 0, 0);
	long count = strtol(argv[2], 0, 0);
	uint8_t buf[16];
	for (long c = 0; c < count; c++)
	{
		host_gpioa.DATA = rnd(); host_gpioa.DIR = rnd(); host_ie = rnd(); host_od = rnd();
		h = 2166136261u; events = 0;
		int op = rnd() % 6, r = 0;
		uint8_t arg = rnd(), size = 1 + rnd() % 8;
		for (int i = 0; i < 16; i++) buf[i] = rnd();
		switch (op) {
			case 0: I2C_Start(); break;
			case 1: I2C_Stop(); break;
			case 2: r = I2C_Read(arg & 1); break;
			case 3: r = I2C_Write(arg); break;
			case 4: r = I2C_ReadBuffer(buf, size); break;
			case 5: r = I2C_WriteBuffer(buf, size); break;
		}
		ev("end", host_gpioa.DATA, host_gpioa.DIR);
		ev("end2", host_ie, host_od);
		for (int i = 0; i < 16; i++) mix(buf[i]);
		printf("%d %3u %d %6d %5lu %08x\n", op, arg, size, r, events, h);
	}
	return 0;
}
