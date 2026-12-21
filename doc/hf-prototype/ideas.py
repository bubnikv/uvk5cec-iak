# Usage: ideas.py TREE IDEA...   adds single ideas to a scratch copy of the stage 1 prototype
import sys
t=sys.argv[1]
def rd(f): return open(t+'/'+f,encoding='utf-8',newline='').read().replace('\r\n','\n')
def wr(f,s): open(t+'/'+f,'w',encoding='utf-8',newline='\n').write(s)
def sub(s,a,b,n=1):
    assert s.count(a)==n,(s.count(a),a); return s.replace(a,b)
r=rd('cec_radio.c'); d=rd('driver/cec_si4735.c')
def fixes():
    global r,d
    r=sub(r,'''				if (NowMode == 0)	//FM MODE SKIP
					return;
''','')
    r=sub(r,'				if (CurrentFunctinIndex == 0)\n				{\n					int32_t','				if (CurrentFunctinIndex == 0 && NowMode != MODE_FM)\n				{\n					int32_t')
    r=sub(r,'				int nowBandIndex = CEC_FindBandIndex(nowKhz);\n				CurrentFreqs[nowBandIndex] = nowKhz;','				const int nowBandIndex = NowMode == MODE_FM ? -1 : CEC_FindBandIndex(nowKhz);\n				if (nowBandIndex >= 0) CurrentFreqs[nowBandIndex] = nowKhz;')
    r=sub(r,'							TuneKhz(textFreq);','							if (NowMode == MODE_FM ? textFreq >= 6400 && textFreq <= 10800 : textFreq >= AMBAND_FREQ_LOW && textFreq <= AMBAND_FREQ_HIGH && arFreq[0] < \'4\')\n							TuneKhz(textFreq);')
def firstdigit():
    global r
    r=sub(r,'				uint8_t inputIndex = 0;\n','				uint8_t inputIndex = 1;\n				arFreq[0] = chkKey + \'0\';\n')
def nohang():
    global d
    d=sub(d,'''    do
    {
        delayMicroseconds(MIN_DELAY_WAIT_SEND_LOOP); // Need check the minimum value.
        Wire_RequestFrom(deviceAddress, 1);
    } while (!(Wire_Read() & 0B10000000));''','''    for (uint16_t n = 0; n < 2000; n++)	// 600 ms: POWER_UP may take 500 ms
    {
        delayMicroseconds(MIN_DELAY_WAIT_SEND_LOOP);
        Wire_RequestFrom(deviceAddress, 1);
        if (Wire_Read() & 0x80)
            return;
    }''')
    a=d.index('void SI4735_getStatus('); b=d.index('    } while (currentStatus.resp.ERR); // If error, try it again',a)
    s=d[a:b].replace('    do\n    {','    uint8_t tries = 3;\n    do\n    {',1); d=d[:a]+s+'    } while (currentStatus.resp.ERR && --tries);'+d[b+len('    } while (currentStatus.resp.ERR); // If error, try it again'):]
def meter():
    global r
    r=sub(r,'''		/*
		if ((refreshCount % 100) == 0)
		{
			CEC_Radio_DrawRSSI(1);
		}
		*/''','''		if (refreshCount % 50 == 0)
			CEC_Radio_DrawRSSI(1);''')
def step9():
    global r
    r=sub(r,'uint16_t lstStep[] = {1, 5, 10, 50, 100, 500, 1000};','uint16_t lstStep[] = {1, 5, 9, 10, 100, 500, 1000};')
def cwpitch():
    global r
    r=sub(r,'(NowMode == MODE_CW ? CW_Tone * 10 : 0)','(NowMode != MODE_CW ? 0 : bandwidthIdx == 4 ? 500 : CW_Tone * 10)')
    r=sub(r,'					else *idx = *idx == 0 ? last : *idx - 1;\n					ApplyAudio();','					else *idx = *idx == 0 ? last : *idx - 1;\n					ApplyAudio();\n					if (NowMode == MODE_CW) ApplyBfo();')
def cwside():	# CW on the other sideband: F cycles LSB, USB, CW, CWR
    global r
    r=sub(r,'const char modeName [5][4] = {"FM", "AM", "LSB", "USB", "CW"};','const char modeName [6][4] = {"FM", "AM", "LSB", "USB", "CW", "CWR"};')
    r=sub(r,'#define MODE_CW  4','#define MODE_CW  4\n#define MODE_CWR 5')
    r=sub(r,'(NowMode == MODE_CW ? CW_Tone * 10 : 0)','(NowMode == MODE_CW ? CW_Tone * 10 : NowMode == MODE_CWR ? -CW_Tone * 10 : 0)')
    r=sub(r,'newMode == 3 || newMode == 4)','newMode >= 3)'); r=sub(r,'newMode == 3 ? 2 : 1);','newMode == MODE_USB || newMode == MODE_CWR ? 2 : 1);')
    r=sub(r,'NowMode != MODE_CW && newMode == MODE_CW','NowMode < MODE_CW && newMode >= MODE_CW'); r=sub(r,'NowMode == MODE_CW && newMode != MODE_CW','NowMode >= MODE_CW && newMode < MODE_CW')
    r=sub(r,'						case 4 :\n							newMode = 2;','						case 4 :\n							newMode = MODE_CWR;\n							break;\n						case 5 :\n							newMode = 2;')
def sync():	# synchronous AM through the SSB patch: AFC on, AVC divider 3, BFO 0, whole kHz
    global r
    r=sub(r,'const char modeName [5][4] = {"FM", "AM", "LSB", "USB", "CW"};','const char modeName [6][4] = {"FM", "AM", "LSB", "USB", "CW", "SAM"};')
    r=sub(r,'#define MODE_CW  4','#define MODE_CW  4\n#define MODE_SYNC 5')
    r=sub(r,'	dialHz = hz;\n','	dialHz = hz;\n	if (NowMode == MODE_SYNC) { SI4735_setFrequency(hz / 1000); ApplyAgc(); return; }\n')
    r=sub(r,'static void ApplyBfo(void)\n{\n','static void ApplyBfo(void)\n{\n	if (NowMode == MODE_SYNC) { SI4735_setSSBBfo2(0); return; }\n')
    r=sub(r,'	currentSSBMode.param.AVCEN = HF_QUALITY;','	currentSSBMode.param.DSP_AFCDIS = NowMode != MODE_SYNC;\n	currentSSBMode.param.AVC_DIVIDER = NowMode == MODE_SYNC ? 3 : 0;\n	currentSSBMode.param.AVCEN = HF_QUALITY;')
    r=sub(r,'newMode == 3 || newMode == 4)','newMode >= 3)'); r=sub(r,'GridKhz(dialHz), SSBFreqStep, newMode == 3 ? 2 : 1);','newMode == MODE_SYNC ? CurrentAMFreq : GridKhz(dialHz), SSBFreqStep, newMode == MODE_USB || newMode == MODE_SYNC ? 2 : 1);')
    r=sub(r,'						case 4 :\n							newMode = 2;','						case 4 :\n							newMode = MODE_SYNC;\n							break;\n						case 5 :\n							newMode = 2;')
def antcap():
    global d
    d=sub(d,'        Wire_Write(currentFrequencyParams.arg.ANTCAPL);\n\n    Wire_EndTransmission();\n    waitToSend();                // Wait for the si473x is ready.\n    currentWorkFrequency = freq; // check it','        Wire_Write(freq >= 1800); // ANTCAPL: automatic below 1800 kHz, 1 on short wave\n\n    Wire_EndTransmission();\n    waitToSend();                // Wait for the si473x is ready.\n    currentWorkFrequency = freq; // check it')
    d=sub(d,'    delay(maxDelaySetFrequency); // For some reason I need to delay here.','    delay(freq < 1800 && currentTune == AM_TUNE_FREQ ? 80 : maxDelaySetFrequency);')
def fm50():
    global r
    r=sub(r,'	if (NowMode == MODE_FM) return;\n#if HF_QUALITY','	if (NowMode == MODE_FM) { sendProperty(0x1100, 1); return; }\n#if HF_QUALITY')
def agcspeed():	# LNA function: ... AGC ON -> AGC SLO -> ATT 0
    global r
    r=sub(r,'static void ApplyAgc(void)\n{\n	SI4735_setAutomaticGainControl(disableAgc, currentAGCAtt);\n}','static bool agcSlow;\nstatic void ApplyAgc(void)\n{\n	SI4735_setAutomaticGainControl(disableAgc, currentAGCAtt);\n}')
    r=sub(r,'	currentSSBMode.param.AVCEN = HF_QUALITY;','	sendProperty(0x3701, agcSlow ? 96 : 24);\n	sendProperty(0x3703, agcSlow ? 248 : 140);\n	currentSSBMode.param.AVCEN = HF_QUALITY;')
    r=sub(r,'						disableAgc = 1;		//AGC DIABLE','						agcSlow = !agcSlow;\n						disableAgc = !agcSlow;')
    r=sub(r,'    		UI_PrintStringSmallNormal("AGC ON", 0, 0, 6);','    		UI_PrintStringSmallNormal(agcSlow ? "AGC SLOW" : "AGC ON", 0, 0, 6);')
def seek():	# long STAR: native AM/FM seek upwards, any key stops it
    global r,d
    r=sub(r,'				SetSI4735ChangeStep(0);\n','				if (NowMode <= MODE_AM && GetKeyPressTime(50) >= 50)\n					Seek();\n				else\n				SetSI4735ChangeStep(0);\n')
    r=sub(r,'bool isNeed4732Init = true;\n','''bool isNeed4732Init = true;
extern si47x_response_status currentStatus;
void seekStation(uint8_t SEEKUP, uint8_t WRAP);
static void Seek(void)
{
	WaitKeyUp();
	const uint16_t p = NowMode == MODE_FM ? 0x1400 : 0x3400;
	sendProperty(p, NowMode == MODE_FM ? 6400 : 150);
	sendProperty(p + 1, NowMode == MODE_FM ? 10800 : 30000);
	sendProperty(p + 2, NowMode == MODE_FM ? 10 : currentWorkFrequency < 1800 ? 9 : 5);
	sendProperty(p + 3, 3);
	sendProperty(p + 4, 10);
	seekStation(1, 1);
	uint8_t n = 0;
	bool stop;
	do {
		delay(20);
		stop = KEYBOARD_Poll() != KEY_INVALID;
		SI4735_getStatus(stop, stop);
		currentWorkFrequency = currentStatus.resp.READFREQH << 8 | currentStatus.resp.READFREQL;
		if ((++n & 7) == 0) CEC_Radio_DrawScreen();
	} while (!stop && !(currentStatus.raw[0] & 1));
}
''')
def battery():
    global r
    r=sub(r,'    CEC_DisplaySmallest("H0.5", 107, 1, true, true);','''    uint16_t volt, cur;
    BOARD_ADC_GetBatteryInfo(&volt, &cur);
    sprintf(tmpBuff, "%3u%%", BATTERY_VoltsToPercent(volt * 760u / gBatteryCalibration[3]));
    CEC_DisplaySmallest(tmpBuff, 107, 1, true, true);''')
    r=sub(r,'#include "helper/battery.h"','#include "helper/battery.h"\n#include "board.h"')
def autoatt():
    global r
    meter()
    r=sub(r,'bool isNeed4732Init = true;\n','''bool isNeed4732Init = true;
static void AutoAtt(void)
{
	static uint8_t level, strong, weak;
	const uint8_t rssi = SI4735_getCurrentRSSI();
	if (NowMode != MODE_AM || disableAgc) { level = 0; return; }
	strong = rssi >= 65 ? strong + 1 : 0;
	weak = rssi < 40 ? weak + 1 : 0;
	uint8_t l = level;
	if (strong >= 3 && l < 36) { l += 6; strong = 0; }
	else if (weak >= 2 && l) { l -= 6; weak = 0; }
	if (l != level) { level = l; SI4735_setAutomaticGainControl(l != 0, l); }
}
''')
    r=sub(r,'			CEC_Radio_DrawRSSI(1);','		{\n			CEC_Radio_DrawRSSI(1);\n			AutoAtt();\n		}')
def squelch():
    global r
    meter()
    r=sub(r,'			CEC_Radio_DrawRSSI(1);','		{\n			CEC_Radio_DrawRSSI(1);\n			static bool muted;\n			const bool m = squelch && SI4735_getCurrentSNR() < squelch;\n			if (m != muted) sendProperty(0x4001, (muted = m) ? 3 : 0);\n		}')
    r=sub(r,'bool isNeed4732Init = true;\n','bool isNeed4732Init = true;\nuint8_t squelch = 0;\n')
    r=sub(r,'				isNeedKeyUpCheck = (CurrentFunctinIndex != 4);','				if (chkKey == KEY_SIDE2 && CurrentFunctinIndex == 3) squelch = (squelch + 3) & 15;\n				isNeedKeyUpCheck = (CurrentFunctinIndex != 4);')
def bksleep():
    global r
    r=sub(r,'	RADIO_SetupRegisters(true);\n	GPIO_ClearBit(&GPIOB->DATA, GPIOB_PIN_BK1080);','	RADIO_SetupRegisters(true);\n	BK4819_Sleep();\n	GPIO_ClearBit(&GPIOB->DATA, GPIOB_PIN_BK1080);')
    r=sub(r,'				LoadSaveConfig(false);	//SAVE\n				return;','				LoadSaveConfig(false);	//SAVE\n				BK4819_RX_TurnOn();\n				RADIO_SetupRegisters(true);\n				return;')
def deemph():	# AM tone: 50 us de-emphasis on
    global r
    r=sub(r,'	if (NowMode == MODE_AM) { SI4735_setBandwidth(bandwidthIdxAM, 1); return; }','	if (NowMode == MODE_AM) { sendProperty(0x3100, 1); SI4735_setBandwidth(bandwidthIdxAM, 1); return; }')
def ppm():
    global r
    r=sub(r,'- currentBFO - (NowMode','- currentBFO * (int32_t)(dialHz / 1000) / 30000 - (NowMode')
def memch():	# MENU held: next normal memory channel below 30 MHz
    global r
    r=sub(r,'				if (++CurrentFunctinIndex > 4)\n					CurrentFunctinIndex = 0;','				if (GetKeyPressTime(50) >= 50) {\n					static uint8_t ch;\n					for (uint8_t n = 0; n < 200; n++) {\n						if (++ch >= 200) ch = 0;\n						const uint32_t f = SETTINGS_FetchChannelFrequency(ch);\n						if (f < 15000 || f > 3000000) continue;\n						if (NowMode == MODE_FM) SetSI4735Mode(MODE_AM);\n						if (IS_SSB) TuneHz(f * 10); else TuneKhz(f / 100);\n						break;\n					}\n				}\n				else if (++CurrentFunctinIndex > 4)\n					CurrentFunctinIndex = 0;')
for i in sys.argv[2:]: globals()[i]()
wr('cec_radio.c',r); wr('driver/cec_si4735.c',d)
