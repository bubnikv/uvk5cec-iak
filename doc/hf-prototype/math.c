// The prototype's own TuneHz() over the whole range, against what the fake chip was really told
#include "cec_radio.c"
#undef printf
#include <stdio.h>
#include <stdlib.h>
#include <sys/mman.h>
extern int printf(const char *, ...);
static uint16_t cf; static int16_t cb; static uint8_t tx[64]; static int ntx; static long tunes, bfos, bad, n; static int maxreg; uint8_t strBuff[32];
void SYSTEM_DelayMs(uint32_t d) {} void SYSTICK_DelayUs(uint32_t d) {} uint32_t millis10(void) { return 0; }
void I2C_Start(void) { ntx = 0; } int I2C_Write(uint8_t b) { tx[ntx++ & 63] = b; return 0; }
int I2C_ReadBuffer(void *p, uint8_t k) { memset(p, 0, k); *(uint8_t *)p = 0x80; return k; } int I2C_WriteBuffer(const void *p, uint8_t k) { return 0; }
void I2C_Stop(void) { if (tx[0] != 0x22) return; if (tx[1] == 0x40) { cf = tx[3] << 8 | tx[4]; tunes++; } if (tx[1] == 0x12 && tx[3] == 1 && tx[4] == 0) { cb = tx[5] << 8 | tx[6]; bfos++; } }
KEY_Code_t KEYBOARD_Poll(void) { return KEY_INVALID; } void EEPROM_ReadBuffer(uint16_t a, void *p, uint8_t k) {} void EEPROM_WriteBuffer(uint16_t a, const void *p) {}
void ST7565_BlitFullScreen(void) {} void stub_log(const char *s) {} long stub_ret(const char *s) { return 0; }
static void check(uint32_t want) {
	int cw = NowMode == MODE_CW ? CW_Tone * 10 : 0, reg = cb; n++;
	long rx = cf * 1000L - reg;	// what the receiver hears as zero beat
	if (abs(reg) > maxreg) maxreg = abs(reg);
	if (rx != (long)want + currentBFO + cw || dialHz != want || cf < 150 || cf > 30000) if (bad++ < 5) printf("  BAD mode %d want %u chip %u bfo %d\n", NowMode, want, cf, cb); }
static void sweep(int step, const char *name) { long t0 = tunes; uint32_t f; TuneHz(150000); tunes = 0; long c = n;
	for (f = 150000; f + step <= 30000000; ) { f += step; TuneHz(f); check(f); } long up = tunes; tunes = 0;
	while (f >= 150000 + step) { f -= step; TuneHz(f); check(f); }
	printf("%-4s step %6d Hz: %8ld steps, retunes up %ld down %ld\n", name, step, n - c, up, tunes); }
int main(int argc, char **v) {
	mmap((void *)0x40000000, 0x1000000, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS | MAP_FIXED, -1, 0);
	SetSI4735Mode(MODE_AM); int m = atoi(v[1]); CW_Tone = 149; currentBFO = m == 3 ? -500 : 500; SetSI4735Mode(m);
	sweep(10, modeName[m]); sweep(100, modeName[m]); sweep(1000, modeName[m]);
	srand(m); uint32_t f = 7100000; long c = n; tunes = 0;	// a tuning knob: back and forth, with jumps
	for (long i = 0; i < 3000000; i++) { int d = (rand() % 201 - 100) * 10; if (rand() % 5000 == 0) f = 150000 + rand() % 2985001 * 10; else if (f + d >= 150000 && f + d <= 30000000) f += d; TuneHz(f); check(f); }
	printf("%-4s random walk: %ld steps, %ld retunes; largest BFO value %d (limit 16383); BAD %ld of %ld\n", modeName[m], n - c, tunes, maxreg, bad, n); return bad != 0; }
