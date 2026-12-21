// Stubs for symbols settings.c references but the load/save paths under test do not need.
#include <stdlib.h>
#include "settings.h"
#include "radio.h"
#include "frequencies.h"
#include "ceccommon.h"
#include "driver/bk4819.h"
#include "helper/battery.h"

uint8_t CW_Tone, HF_DualWatch, HF_DualVol, CEC_LiveSeekMode;
#ifdef ENABLE_CEC_CWTX
uint8_t CW_KeyType, CW_WPM, CW_TXDelay;
struct ST_CW_ADC CW_ADC;
#endif
uint16_t gBatteryCalibration[6];
VFO_Info_t *gRxVfo;

#include <stdio.h>
#define bad() do { fprintf(stderr, "stub called: %s\n", __func__); abort(); } while (0)
void BK4819_WriteRegister(BK4819_REGISTER_t Register, uint16_t Data) { (void)Register; (void)Data; bad(); }
FREQUENCY_Band_t FREQUENCY_GetBand(uint32_t Frequency) { (void)Frequency; bad(); return 0; }
bool RADIO_CheckValidChannel(uint16_t channel, bool checkScanList, uint8_t scanList) { (void)channel; (void)checkScanList; (void)scanList; bad(); return 0; }
void RADIO_InitInfo(VFO_Info_t *pInfo, const uint8_t ChannelSave, const uint32_t Frequency) { (void)pInfo; (void)ChannelSave; (void)Frequency; bad(); }
void SetMR_ChannelAttributes(int channel, ChannelAttributes_t att) { (void)channel; (void)att; bad(); }
int printf_(const char *f, ...) { (void)f; bad(); return 0; }
#ifdef ENABLE_DTMF_CALLING
#include <string.h>
bool DTMF_ValidateCodes(char *pCode, const unsigned int size)
{
	for (unsigned int i = 0; i < size; i++)
		if (pCode[i] == 0 || pCode[i] == (char)0xFF) { pCode[i] = 0; return i > 0; }
		else if (!strchr("0123456789ABCD*#", pCode[i])) return false;
	return true;
}
#endif
