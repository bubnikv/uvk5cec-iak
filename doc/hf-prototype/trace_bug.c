// Runs the real CEC_Radio_Work() against a fake SI4732 with a virtual clock. Usage: trace SCRIPT [-v]
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <stdbool.h>
#include <sys/mman.h>
#define K_INV 19
enum { K0, K1, K2, K3, K4, K5, K6, K7, K8, K9, KMENU, KUP, KDOWN, KEXIT, KSTAR, KF, KPTT, KS2, KS1 };
extern void CEC_Radio_Work(void);
char strBuff[256];
static uint64_t us; static int verbose;
static uint16_t chip_freq; static int16_t chip_bfo;
struct ev { int key; int hold; char name[24]; };
static struct ev evs[200]; static int nev, cur = -1; static uint64_t t_press, t_rel; static bool ready;
static int tunes, bfos, props, others, draws; static uint64_t t_first, t_last; static char detail[8192]; static char disp[64], small[64];
static double audio_gap;	// ms after the key press until the last retune is complete (spec 80 ms each)
void SYSTEM_DelayMs(uint32_t d) { us += d * 1000ull; }
void SYSTICK_DelayUs(uint32_t d) { us += d; }
uint32_t millis10(void) { return us / 10000; }
static uint8_t tx[64]; static int ntx, rd;
void I2C_Start(void) { ntx = 0; us += 4; }
int I2C_Write(uint8_t b) { if (ntx < 64) tx[ntx++] = b; us += 40; return 0; }
static uint8_t last_cmd;
int I2C_ReadBuffer(void *p, uint8_t n) {
	uint8_t *d = p; memset(d, 0, n); d[0] = 0x80; us += 50 * n; rd = 1;
	if ((last_cmd == 0x42 || last_cmd == 0x22) && n > 3) { d[2] = chip_freq >> 8; d[3] = chip_freq; }
	if ((last_cmd == 0x43 || last_cmd == 0x23) && n > 5) { d[4] = 30; d[5] = 12; }
	return n; }
int I2C_WriteBuffer(const void *p, uint8_t n) { const uint8_t *d = p; while (n--) I2C_Write(*d++); return 0; }
static long lines;
void I2C_Stop(void) {
	us += 4; if (tx[0] != 0x22 || ntx < 2) return;
	last_cmd = tx[1]; char b[80] = "";
	if (tx[1] == 0x15 || tx[1] == 0x16) { lines++; static FILE *rf; if (!rf && getenv("ROWS")) rf = fopen(getenv("ROWS"), "wb"); if (rf) { fwrite(tx + 1, 1, 8, rf); fflush(rf); } return; }
	if (tx[1] == 0x40 || tx[1] == 0x20) { unsigned nf = tx[3] << 8 | tx[4]; bool bad = tx[1] == 0x40 ? nf < 149 || nf > 30000 : nf < 6400 || nf > 10800; if (bad) printf("      chip rejects %u (error bit), stays on %u\n", nf, chip_freq); else chip_freq = nf; tunes++; sprintf(b, "TUNE %u kHz (arg1 %02x cap %d)", chip_freq, tx[2], ntx > 6 ? tx[6] : tx[5]); audio_gap = (us - t_press) / 1000. + 80; }
	else if (tx[1] == 0x12) { unsigned p = tx[3] << 8 | tx[4], v = tx[5] << 8 | tx[6];
		if (p == 0x100) { bfos++; chip_bfo = v; sprintf(b, "BFO %d", (int16_t)v); } else { props++; sprintf(b, "PROP %04x=%04x", p, v); } }
	else if (tx[1] == 0x48 || tx[1] == 0x28) { others++; sprintf(b, "AGC dis=%d idx=%d", tx[2], tx[3]); }
	else if (tx[1] == 0x01) sprintf(b, "POWER_UP %02x %02x", tx[2], tx[3]);
	else if (tx[1] == 0x11) sprintf(b, "POWER_DOWN");
	if (b[0]) { if (!t_first) t_first = us; t_last = us; if (strlen(detail) < 8000) sprintf(detail + strlen(detail), "      +%7.1f ms  %s\n", ready ? (us - t_press) / 1000. : us / 1000., b); }
}
static void report(const char *n) {
	double rf = chip_freq + (chip_bfo ? -chip_bfo / 1000. : 0);
	printf("%-26s retunes %3d  BFO writes %3d  property writes %3d  redraws %3d  chip %u kHz BFO %d  display [%s][%s]\n", n, tunes, bfos, props + others, draws, chip_freq, chip_bfo, disp, small);
	if (tunes) printf("      audio disturbed until about %.0f ms after the key press (80 ms per tune, AN332 table 32)\n", audio_gap);
	if (lines) printf("      patch rows sent: %ld\n", lines);
	if (verbose) fputs(detail, stdout);
	tunes = bfos = props = others = draws = 0; t_first = 0; detail[0] = 0; lines = 0; audio_gap = 0; }
int KEYBOARD_Poll(void) {
	us += 150;
	if (!ready) { ready = true; report("(start)"); cur = 0; t_press = us + 1000000; t_rel = t_press + evs[0].hold * 1000ull; }
	if (cur < nev && us >= t_rel + 1200000) { report(evs[cur].name); cur++; if (cur < nev) { t_press = us + 1000; t_rel = t_press + evs[cur].hold * 1000ull; } }
	if (cur >= nev) exit(0);
	return us >= t_press && us < t_rel ? evs[cur].key : K_INV; }
void EEPROM_ReadBuffer(uint16_t a, void *p, uint8_t n) { memset(p, 0xff, n); }
void EEPROM_WriteBuffer(uint16_t a, const void *p) { const uint16_t *w = p; printf("      EEPROM %04x: %u %u %u %u\n", a, w[0], w[1], w[2], w[3]); }
void ST7565_BlitFullScreen(void) { draws++; us += 4000; }
void UI_DisplayFrequency(const char *s, uint8_t x, uint8_t y, bool c) { snprintf(disp, sizeof disp, "%s", s); }
void CEC_DisplaySmallest(const char *s, uint8_t x, uint8_t y, bool sb, bool f) { if (y == 9) snprintf(small, sizeof small, "%s", s); }
void stub_log(const char *n) {} long stub_ret(const char *n) { return 0; }
static const struct { const char *n; int k; } names[] = { {"0",K0},{"1",K1},{"2",K2},{"3",K3},{"4",K4},{"5",K5},{"6",K6},{"7",K7},{"8",K8},{"9",K9},{"MENU",KMENU},{"UP",KUP},{"DOWN",KDOWN},{"EXIT",KEXIT},{"STAR",KSTAR},{"F",KF},{"SIDE1",KS1},{"SIDE2",KS2} };
int main(int c, char **v) {
	mmap((void *)0x40000000, 0x1000000, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS | MAP_FIXED, -1, 0);
	verbose = c > 2; char *t = strtok(strdup(v[1]), " ");
	for (; t; t = strtok(0, " ")) { char k[20]; int h = 60, rep = 1; sscanf(t, "%19[^:]:%d", k, &h);
		int i; for (i = 0; i < sizeof names / sizeof *names; i++) if (!strcmp(names[i].n, k)) break;
		if (i == sizeof names / sizeof *names) { fprintf(stderr, "key %s?\n", k); return 2; }
		evs[nev].key = names[i].k; evs[nev].hold = h; snprintf(evs[nev++].name, 24, "%s for %d ms", k, h); }
	CEC_Radio_Work(); printf("returned\n"); }
