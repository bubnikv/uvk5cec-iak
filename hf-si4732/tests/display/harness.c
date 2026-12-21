// Differential test of UI_DisplayMenu. Usage: harness SEED COUNT
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>
#include "ui/menu.h"
#include "app/menu.h"
#include "radio.h"
#include "misc.h"
#undef printf
#undef sprintf

struct stub_data { unsigned char *p; size_t size; const char *name; };
extern struct stub_data g_stub_data[];
extern const size_t g_stub_data_count;

static uint32_t seed;
static uint32_t rnd(void) { seed = seed * 1103515245u + 12345u; return seed >> 8; }
static uint32_t h;
static char out[1 << 14];
static size_t out_len;
static void logf_(const char *f, ...)
{
	va_list va; va_start(va, f);
	int n = vsnprintf(out + out_len, sizeof(out) - out_len, f, va);
	va_end(va);
	if (n > 0 && out_len + n < sizeof(out)) out_len += n;
}

static VFO_Info_t vfo;
VFO_Info_t *gTxVfo = &vfo;
static uint32_t ret_salt;
void stub_log(const char *name) { logf_("%s;", name); }
long stub_ret(const char *name)
{
	uint32_t x = 2166136261u ^ ret_salt;
	while (*name) x = (x ^ (uint8_t)*name++) * 16777619u;
	return x % 7;
}

// functions with results the display code uses
void UI_PrintString(const char *s, uint8_t a, uint8_t b, uint8_t line, uint8_t w) { logf_("P[%s]%u,%u,%u,%u;", s, a, b, line, w); }
void UI_PrintStringSmallNormal(const char *s, uint8_t a, uint8_t b, uint8_t line) { logf_("S[%s]%u,%u,%u;", s, a, b, line); }
void UI_GenerateChannelStringEx(char *p, const bool prefix, const uint8_t ch) { sprintf(p, "CH%d-%03u", prefix, ch); }
void SETTINGS_FetchChannelName(char *p, const int ch) { if (ch % 3) sprintf(p, "NAME%d", ch); else p[0] = 0; }
uint32_t SETTINGS_FetchChannelFrequency(const int ch) { return 14400000u + 12500u * (uint32_t)ch; }
const char *INPUTBOX_GetAscii(void) { return "1234567890"; }
uint8_t FREQUENCY_GetStepIdxFromSortedIdx(uint8_t i) { return i % 8; }
bool DTMF_GetContact(const int i, char *p) { if (i & 1) { memcpy(p, "CONTACT1ID12", 12); return true; } return false; }

int main(int argc, char **argv)
{
	seed = strtoul(argv[1], 0, 0);
	long count = strtol(argv[2], 0, 0);
	unsigned items = 0;
	while (MenuList[items].name[0]) items++;
	for (long c = 0; c < count; c++)
	{
		for (size_t i = 0; i < g_stub_data_count; i++)
			for (size_t j = 0; j < g_stub_data[i].size + 256; j++)
			{
				uint32_t r = rnd() % 8;
				g_stub_data[i].p[j] = j >= g_stub_data[i].size ? 0 : r < 4 ? rnd() % 3 : r < 6 ? 32 + rnd() % 90 : (uint8_t)rnd();
			}
		for (size_t j = 0; j < sizeof(vfo); j++) ((uint8_t *)&vfo)[j] = rnd();
		gMenuListCount = items;
		gMenuCursor = rnd() % items;
		gIsInSubMenu = rnd() & 1;
		edit_index = (int)(rnd() % 14) - 2;
		for (int i = 0; i < 16; i++) edit[i] = 'a' + rnd() % 26;
		edit[16] = 0;
		int32_t min, max;
		const int id = UI_MENU_GetCurrentMenuId();
		if (MENU_GetLimits(id, &min, &max) == 0)
			gSubMenuSelection = min + (int32_t)(rnd() % (uint32_t)(max - min + 1));
		else
			gSubMenuSelection = (int32_t)(rnd() % 200);
		ret_salt = rnd();
		out_len = 0;
		UI_DisplayMenu();
		h = 2166136261u;
		for (size_t i = 0; i < g_stub_data_count; i++)
			for (size_t j = 0; j < g_stub_data[i].size + 256; j++)
				h = (h ^ g_stub_data[i].p[j]) * 16777619u;
		for (size_t j = 0; j < sizeof(vfo); j++) h = (h ^ ((uint8_t *)&vfo)[j]) * 16777619u;
		printf("%3d %6d %08x %.*s\n", id, gSubMenuSelection, h, (int)out_len, out);
	}
	return 0;
}
