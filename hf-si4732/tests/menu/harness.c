// Differential test of MENU_ShowCurrentSetting / MENU_AcceptSetting.
// Usage: harness SEED COUNT  - prints one line per case: mode, menu id, selection, hash of all state
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include "app/menu.h"
#include "ui/menu.h"
#include "radio.h"
#undef printf

struct stub_data { unsigned char *p; size_t size; const char *name; };
extern struct stub_data g_stub_data[];
extern const size_t g_stub_data_count;

static uint32_t seed;
static uint32_t rnd(void) { seed = seed * 1103515245u + 12345u; return seed >> 8; }

static VFO_Info_t vfo;
VFO_Info_t *gTxVfo = &vfo;
static uint8_t menu_id;
int UI_MENU_GetCurrentMenuId() { return menu_id; }

static char call_log[4096];
static size_t call_len;
static uint32_t ret_salt;
void stub_log(const char *name)
{
	size_t n = strlen(name);
	if (call_len + n + 2 < sizeof(call_log)) { memcpy(call_log + call_len, name, n); call_len += n; call_log[call_len++] = ';'; }
}
long stub_ret(const char *name)
{
	uint32_t h = 2166136261u ^ ret_salt;
	while (*name) h = (h ^ (uint8_t)*name++) * 16777619u;
	return h % 7;	// small values, used as indexes and counts
}

static uint32_t hash(uint32_t h, const void *p, size_t n)
{
	for (size_t i = 0; i < n; i++) h = (h ^ ((const uint8_t *)p)[i]) * 16777619u;
	return h;
}

static uint8_t rbyte(void)
{
	uint32_t r = rnd() % 8;
	return r < 5 ? (uint8_t)(rnd() % 3) : r < 7 ? (uint8_t)(rnd() % 16) : (uint8_t)rnd();
}

int main(int argc, char **argv)
{
	seed = strtoul(argv[1], 0, 0);
	long count = strtol(argv[2], 0, 0);
	for (long c = 0; c < count; c++)
	{
		for (size_t i = 0; i < g_stub_data_count; i++)
			for (size_t j = 0; j < g_stub_data[i].size + 256; j++)
				g_stub_data[i].p[j] = (j < g_stub_data[i].size) ? rbyte() : 0;
		for (size_t j = 0; j < sizeof(vfo); j++)
			((uint8_t *)&vfo)[j] = rbyte();
		*(uint8_t *)&gSubMenu_SIDEFUNCTIONS_size = rnd() % 8;
		menu_id = (rnd() % 4) ? rnd() % (MENU_BATCAL + 8) : rnd();
		uint32_t r = rnd() % 4;
		gSubMenuSelection = r == 0 ? (int32_t)rnd() - (1 << 23) : r == 1 ? (int32_t)(rnd() % 400) - 5 : (int32_t)(rnd() % 12);
		ret_salt = rnd();
		call_len = 0;
		const int mode = rnd() % 2;
		const int32_t sel = gSubMenuSelection;
		if (mode)
			MENU_AcceptSetting();
		else
			MENU_ShowCurrentSetting();
		uint32_t h = 2166136261u;
		for (size_t i = 0; i < g_stub_data_count; i++)
			h = hash(h, g_stub_data[i].p, g_stub_data[i].size + 256);
		h = hash(h, &vfo, sizeof(vfo));
		if (gTxVfo != &vfo) h ^= 0xDEADBEEF;
		h = hash(h, call_log, call_len);
		printf("%d %3u %9d -> %9d %08x %.*s\n", mode, menu_id, sel, gSubMenuSelection, h, (int)call_len, call_log);
	}
	return 0;
}
