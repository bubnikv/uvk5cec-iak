// Host harness for SETTINGS_InitEEPROM / SETTINGS_SaveSettings.
// Usage: harness MODE SEED COUNT > out
//   MODE 0: random EEPROM image -> InitEEPROM -> dump all settings state
//   MODE 1: random EEPROM image -> InitEEPROM -> SaveSettings -> dump EEPROM image
//   MODE 2: random EEPROM image, random bytes in all settings state -> SaveSettings -> dump EEPROM image
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "settings.h"
#include "misc.h"
#include "ceccommon.h"
#undef printf
#undef sprintf
#undef putchar

uint8_t EE[0x2000];
void EEPROM_ReadBuffer(uint16_t Address, void *pBuffer, uint8_t Size)
{
	for (unsigned i = 0; i < Size; i++) ((uint8_t *)pBuffer)[i] = EE[(Address + i) & 0x1FFF];
}
void EEPROM_WriteBuffer(uint16_t Address, const void *pBuffer)
{
	if (pBuffer == NULL || Address >= 0x2000) return;
	memcpy(&EE[Address], pBuffer, 8);
}

static uint32_t rng;
static uint8_t rnd(void) { rng = rng * 1103515245u + 12345u; return rng >> 16; }

struct { void *p; size_t n; const char *name; } vars[] = {
#define V(x) { (void *)&(x), sizeof(x), #x }
	V(gEeprom), V(gSetting_F_LOCK), V(gSetting_350TX), V(gSetting_200TX), V(gSetting_500TX),
	V(gSetting_350EN), V(gSetting_ScrambleEnable), V(gSetting_live_DTMF_decoder),
	V(gSetting_battery_text), V(gSetting_backlight_on_tx_rx), V(gMR_ChannelAttributes),
#ifdef ENABLE_UART_AES_LOCK
	V(gCustomAesKey), V(bHasCustomAesKey),
#endif
	V(CEC_LiveSeekMode), V(CW_Tone), V(HF_DualVol), V(HF_DualWatch),
#ifdef ENABLE_AM_FIX
	V(gSetting_AM_fix),
#endif
#ifdef ENABLE_AUDIO_BAR
	V(gSetting_mic_bar),
#endif
#ifdef ENABLE_CEC_CWTX
	V(CW_KeyType), V(CW_WPM), V(CW_TXDelay), V(CW_ADC),
#endif
};
#define NV (sizeof(vars) / sizeof(vars[0]))

static void dump(const void *p, size_t n)
{
	static char line[2 * sizeof(EE) + 1];
	const uint8_t *b = p;
	for (size_t i = 0; i < n; i++) {
		line[2 * i] = "0123456789abcdef"[b[i] >> 4];
		line[2 * i + 1] = "0123456789abcdef"[b[i] & 15];
	}
	line[2 * n] = '\n';
	fwrite(line, 1, 2 * n + 1, stdout);
}

int main(int argc, char **argv)
{
	int mode = atoi(argv[1]);
	unsigned seed = atoi(argv[2]), count = atoi(argv[3]);
	for (unsigned c = 0; c < count; c++) {
		rng = seed + c * 7919u;
		for (unsigned i = 0; i < sizeof(EE); i++) EE[i] = rnd();
		// Bias the settings area towards small values, where the range checks are.
		for (unsigned i = 0x0E70; i < 0x0F48; i++) if (rnd() & 1) EE[i] = rnd() % 24;
		if (rnd() & 1) memset(&EE[0x0F30], 0xFF, 16);	// no custom AES key: load runs to the end
		for (size_t v = 0; v < NV; v++) memset(vars[v].p, 0x5A, vars[v].n);
		if (mode == 0) {
			SETTINGS_InitEEPROM();
			for (size_t v = 0; v < NV; v++) dump(vars[v].p, vars[v].n);
		} else {
			if (mode == 1) SETTINGS_InitEEPROM();
			else for (size_t v = 0; v < NV; v++) for (size_t i = 0; i < vars[v].n; i++) ((uint8_t *)vars[v].p)[i] = rnd();
			SETTINGS_SaveSettings();
			dump(EE, sizeof(EE));
		}
	}
	return 0;
}
