# Usage: proto.py TREE  - turns a scratch copy of hf-si4732 into the prototype. HF_* switches come from hf_cfg.h
import sys,re
t=sys.argv[1]
def rd(f): return open(t+'/'+f,encoding='utf-8',newline='').read().replace('\r\n','\n')
def wr(f,s): open(t+'/'+f,'w',encoding='utf-8',newline='\n').write(s)
def sub(s,a,b,n=1):
    assert s.count(a)==n,(s.count(a),a); return s.replace(a,b)
r=rd('cec_radio.c')
r=sub(r,'#include "driver/patch_ssb_compressed.h"','#include "hf_cfg.h"\n#if HF_TIGHT\n#include "patch_tight.h"\n#else\n#include "driver/patch_ssb_compressed.h"\n#endif\n//')
r=sub(r,'const uint16_t size_content = sizeof ssb_patch_content;','#if !HF_TIGHT\nconst uint16_t size_content = sizeof ssb_patch_content;')
r=sub(r,'const uint16_t cmd_0x15_size = sizeof cmd_0x15;         // Array of lines where the 0x15 command occurs in the patch content.','const uint16_t cmd_0x15_size = sizeof cmd_0x15;\n#endif')
# tuning: dial frequency in Hz, the chip stays on a 24 kHz grid and the BFO covers +-14 kHz around it
new=r'''
extern si47x_ssb_mode currentSSBMode;
static uint32_t dialHz;		// SSB/CW frequency on the display
static const uint32_t stepsSSB[] = {10, 50, 100, 500, 1000, 10000, 100000};
static const char *const bandwidthAM[] = {"6.0", "4.0", "3.0", "2.0", "1.0", "1.8", "2.5"};
static uint8_t bandwidthIdxAM = 1;
#define BFO_LIMIT 14000
#define GRID_KHZ  24
#define IS_SSB (NowMode >= MODE_LSB)

static uint16_t GridKhz(uint32_t hz)
{
	uint16_t k = (hz + GRID_KHZ * 500) / (GRID_KHZ * 1000) * GRID_KHZ;
	return k < 150 ? 150 : k > 30000 ? 30000 : k;
}

static void ApplyBfo(void)
{
	SI4735_setSSBBfo2((int32_t)currentWorkFrequency * 1000 - (int32_t)dialHz - currentBFO - (NowMode == MODE_CW ? CW_Tone * 10 : 0));
}

static void ApplyAgc(void)
{
	SI4735_setAutomaticGainControl(disableAgc, currentAGCAtt);
}

// Tune SSB/CW. Only leaving the +-14 kHz window around the grid point retunes (and mutes) the chip.
static void TuneHz(uint32_t hz)
{
	if (hz < 150000) hz = 30000000;
	else if (hz > 30000000) hz = 150000;
	dialHz = hz;
	const int32_t offset = (int32_t)hz - (int32_t)currentWorkFrequency * 1000;
	if (offset > BFO_LIMIT || offset < -BFO_LIMIT) {
		SI4735_setFrequency(GridKhz(hz));
		ApplyAgc();
	}
	ApplyBfo();
}

static uint16_t DialKhz(void)
{
	return IS_SSB ? dialHz / 1000 : SI4735_getFrequency();
}

static void TuneKhz(uint16_t khz)
{
	if (IS_SSB) TuneHz(khz * 1000u);
	else SI4735_setFrequency(khz);
}

// After a mode or setting change, not after every key
static void ApplyAudio(void)
{
	SI4735_setAvcAmMaxGain(HF_AVC_GAIN);
	if (NowMode == MODE_FM) return;
#if HF_QUALITY
	setAmSoftMuteMaxAttenuation(0);
#endif
	ApplyAgc();
	if (NowMode == MODE_AM) { SI4735_setBandwidth(bandwidthIdxAM, 1); return; }
	currentSSBMode.param.AVCEN = HF_QUALITY;
	currentSSBMode.param.SBCUTFLT = !(bandwidthIdx == 0 || bandwidthIdx >= 4);
	SI4735_setSSBAudioBandwidth(bandwidthIdx);
}

// One step, then keep stepping while the key is held
static void TuneWhileHeld(KEY_Code_t key, uint32_t step)
{
	void CEC_Radio_DrawScreen(void);
	const bool up = key == KEY_UP || key == KEY_1;
	uint8_t n = 0;
	do {
		if (IS_SSB) TuneHz(up ? dialHz + step : dialHz - step);
		else if (up) SI4735_frequencyUp();
		else SI4735_frequencyDown();
		if ((n & 7) == 0) CEC_Radio_DrawScreen();
		uint8_t wait = n++ ? 2 : 25;	// 250 ms before repeating, then 50 steps/s
		if (n == 255) n = 7;
		while (wait-- && KEYBOARD_Poll() == key) delay(10);
	} while (KEYBOARD_Poll() == key);
}
'''
a=r.index('void SetSSBConfig()'); b=r.index('void SetSI4735Mode(uint8_t newMode)')
r=r[:a]+'\n#if HF_TIGHT\n'+r'''
static void SendRow(const uint8_t *row)
{
	Wire_BeginTransmission(SI473X_ADDR_SEN_LOW);
	for (uint8_t i = 0; i < 8; i++) Wire_Write(row[i]);
	Wire_EndTransmission();
	waitToSend();
}
static void SendPatch(const uint8_t *p, uint16_t size)
{
	const uint8_t *const end = p + size;
	while (p < end) {
		uint8_t row[8] = {0x15, 0};
		uint16_t len = *p++;
		if (len & 0x80) len = (len & 0x7F) << 8 | *p++;
		row[2] = len >> 8; row[3] = len;
		memcpy(row + 4, p, 4); p += 4;
		SendRow(row);
		row[0] = 0x16;
		while (len) {
			const uint8_t n = len < 7 ? len : 7;
			memset(row + 1, 0, 7); memcpy(row + 1, p, n);
			p += n; len -= n;
			SendRow(row);
		}
	}
}
static void PatchStart(void)
{
	queryLibraryId();
	patchPowerUp();
	delay(50);
}
#endif
'''+r[b:]
# declarations go before the drawing code, which needs them
k=r.index('uint16_t CurrentFreqs[20];'); r=r[:k]+new+'\n'+r[k:]
r=sub(r,'SI4735_loadCompressedPatch(ssb_patch_content, size_content, cmd_0x15, cmd_0x15_size, 1);','''
#if HF_TIGHT
			PatchStart();
			SendPatch(patch_ssb_common, sizeof(patch_ssb_common));
#if HF_V1SSB
			SendPatch(patch_ssb_extra, sizeof(patch_ssb_extra));
#else
			SendPatch(patch_ssb_end, sizeof(patch_ssb_end));
#endif
			currentSSBMode.param.DSP_AFCDIS = 1;
			SI4735_setSSBAudioBandwidth(1);
			delay(25);
#else
			SI4735_loadCompressedPatch(ssb_patch_content, size_content, cmd_0x15, cmd_0x15_size, 1);
#endif''')
r=sub(r,'SI4735_setSSB(AMBAND_FREQ_LOW, AMBAND_FREQ_HIGH, CurrentAMFreq, SSBFreqStep, newMode == 3 ? 2 : 1);','dialHz = CurrentAMFreq * 1000u + dialRest;\n\t\tSI4735_setSSB(AMBAND_FREQ_LOW, AMBAND_FREQ_HIGH, GridKhz(dialHz), SSBFreqStep, newMode == 3 ? 2 : 1);')
r=sub(r,'''	SI4735_setSSBAutomaticVolumeControl(false);

	SetSSBConfig();
''','''	ApplyAudio();
	if (IS_SSB) ApplyBfo();
''')
r=sub(r,'''	//SendMixSignal();

	if (newMode == 0)''','''	// USB, LSB and CW keep the digits below 1 kHz
	const uint16_t dialRest = IS_SSB && newMode >= MODE_LSB && dialHz / 1000 == CurrentAMFreq ? dialHz % 1000 : 0;
#if HF_V1AM
	if (newMode == MODE_AM && NowMode != MODE_AM) {
		PatchStart();
		SendPatch(patch_am, sizeof(patch_am));
		delay(25);
		lastMode = AM_CURRENT_MODE;	// already powered up, with the patch
		setPowerUp(0, 0, 0, XOSCEN_CRYSTAL, AM_CURRENT_MODE, SI473X_ANALOG_AUDIO);
	}
#endif
	if (newMode == 0)''')
r=sub(r,'	currentStep = lstStep[nowStep];\n\n	uint16_t tmpFreq = SI4735_getFrequency();','	currentStep = lstStep[nowStep];\n\n	uint16_t tmpFreq = DialKhz();')
# drawing
r=sub(r,'	uint8_t tmpBuff[16];\n//    uint16_t tmpFreq = 14074;' if 'uint8_t tmpBuff[16];\n//    uint16_t tmpFreq' in r else '	uint8_t tmpBuff[32];\n//    uint16_t tmpFreq = 14074;','	uint8_t tmpBuff[32];')
r=sub(r,'''	uint16_t tmpFreq = SI4735_getFrequency();
	gAskToSave''','''	uint16_t tmpFreq = DialKhz();
	const char *const bwName = NowMode == MODE_AM ? bandwidthAM[bandwidthIdxAM] : bandwitdth[bandwidthIdx];
	gAskToSave''')
r=sub(r,'''	sprintf(tmpBuff, "%-5s %4uKhz %s %3sK",bandTypeName,  currentStep, tmpLnaStr, bandwitdth[bandwidthIdx] );''','''	const uint32_t stepHz = IS_SSB ? stepsSSB[dispStep] : currentStep * 1000u;
	const bool stepInHz = stepHz < 1000;
	sprintf(tmpBuff, "%-5s %4u%s %s %3sK", bandTypeName, stepInHz ? stepHz : stepHz / 1000, stepInHz ? " Hz" : "Khz", tmpLnaStr, bwName);''')
r=sub(r,'''	sprintf(tmpBuff, "%03d", currentBFO);
    CEC_DisplaySmallest(tmpBuff, 105, 9, false, true);''','''	if (IS_SSB) {	// 10 Hz digits behind the big frequency
		sprintf(tmpBuff, ".%02u", dialHz / 10 % 100);
		CEC_DisplaySmallest(tmpBuff, 105, 9, false, true);
	}''')
r=sub(r,'''		sprintf(tmpBuff, "STEP:%5dKhz", currentStep);''','''		sprintf(tmpBuff, "STEP:%5d%s", stepInHz ? stepHz : stepHz / 1000, stepInHz ? "Hz" : "Khz");''')
r=sub(r,'''		sprintf(tmpBuff, "BW:%3sKhz", bandwitdth[bandwidthIdx]);''','''		sprintf(tmpBuff, "BW:%3sKhz", bwName);''')
# underline: below 1 kHz it goes under the small digits
r=sub(r,'    UI_DrawRectangleBuffer(gFrameBuffer, drawStepUnderLineX , 22, drawStepUnderLineX + 13, 23, true);','''	if (IS_SSB) drawStepUnderLineX = dispStep < 4 ? 105 : dispStep == 4 ? 88 : dispStep == 5 ? 74 : 61;
    UI_DrawRectangleBuffer(gFrameBuffer, drawStepUnderLineX , 22, drawStepUnderLineX + 13, 23, true);''')
# keys
r=sub(r,'''		KEY_Code_t chkKey = GetKeyValue();
		if (chkKey != KEY_INVALID)
		{
			BACKLIGHT_TurnOn();
''','''		KEY_Code_t chkKey = KEYBOARD_Poll();
		if (chkKey == KEY_UP || chkKey == KEY_DOWN || (IS_SSB && (chkKey == KEY_1 || chkKey == KEY_4)))
		{
			BACKLIGHT_TurnOn();
			TuneWhileHeld(chkKey, chkKey == KEY_1 || chkKey == KEY_4 ? 10 : stepsSSB[SSBFreqStep]);
			refreshCount = 0;
			gAskToSave = true;
		}
		else if (chkKey != KEY_INVALID)
		{
			delay(250);
			BACKLIGHT_TurnOn();
''')
r=sub(r,'''			else if (chkKey == KEY_UP)
				SI4735_frequencyUp();
			else if (chkKey == KEY_DOWN)
				SI4735_frequencyDown();
''','')
r=sub(r,'''				int nowBandIndex = CEC_FindBandIndex(currentWorkFrequency);
				CurrentFreqs[nowBandIndex] = currentWorkFrequency;''','''				const uint16_t nowKhz = DialKhz();
				int nowBandIndex = CEC_FindBandIndex(nowKhz);
				CurrentFreqs[nowBandIndex] = nowKhz;''')
r=sub(r,'''							SetSI4735Mode(swband[indexOffset + chkKey - 1].currentMode);
							//}

							SI4735_setFrequency(CurrentFreqs[indexOffset + chkKey - 1]);  //swband[_newIndex].currentFreq);''','''							CurrentAMFreq = CurrentFreqs[indexOffset + chkKey - 1];
							SetSI4735Mode(swband[indexOffset + chkKey - 1].currentMode);''')
r=sub(r,'int32_t tmpFreq = SI4735_getFrequency();','int32_t tmpFreq = DialKhz();')
r=sub(r,'						SI4735_setFrequency(CurrentFreqs[_newIndex]);  //swband','						TuneKhz(CurrentFreqs[_newIndex]);  //swband')
r=sub(r,'							SI4735_setFrequency(textFreq);  //swband','							TuneKhz(textFreq);  //swband')
r=sub(r,'''					bandwidthIdx += (chkKey == KEY_SIDE1 ? 1 : -1);
					if (bandwidthIdx == 255)
						bandwidthIdx = 5;
					else if (bandwidthIdx == 6)
					    bandwidthIdx = 0;
''','''					uint8_t *const idx = NowMode == MODE_AM ? &bandwidthIdxAM : &bandwidthIdx;
					const uint8_t last = NowMode == MODE_AM ? 6 : 5;
					if (chkKey == KEY_SIDE1) *idx = *idx == last ? 0 : *idx + 1;
					else *idx = *idx == 0 ? last : *idx - 1;
					ApplyAudio();
''')
r=sub(r,'					//SI4735_setAutomaticGainControl(disableAgc, currentAGCAtt);\n','					ApplyAudio();\n')
r=sub(r,'''					currentBFO += (chkKey == KEY_SIDE1 ? 5 : -5);
''','''					currentBFO += (chkKey == KEY_SIDE1 ? 5 : -5);
					if (IS_SSB) ApplyBfo();
''')
a=r.index('			else if (chkKey == KEY_1 || chkKey == KEY_4)\n			{\n      			currentBFO +='); b=r.index('			else if (chkKey == KEY_EXIT)\n			{\n				keyPressTime'); r=r[:a]+r[b:]
r=sub(r,'			SetSSBConfig();\n			refreshCount = 0;','			refreshCount = 0;')
r=sub(r,'''		bandwidthIdx =   SI4735_ROM1.bandwidth < MAX_BANDWIDTH_COUNT ? SI4735_ROM1.bandwidth : DEFAULT_BANDWIDTH_INDEX;''','''		bandwidthIdx = (SI4735_ROM1.bandwidth & 15) < MAX_BANDWIDTH_COUNT ? SI4735_ROM1.bandwidth & 15 : DEFAULT_BANDWIDTH_INDEX;
		bandwidthIdxAM = SI4735_ROM1.bandwidth >> 4 < 7 ? SI4735_ROM1.bandwidth >> 4 : 1;''')
r=sub(r,'		SI4735_ROM1.bandwidth = bandwidthIdx;','		SI4735_ROM1.bandwidth = bandwidthIdx | bandwidthIdxAM << 4;')
wr('cec_radio.c',r)
open(t+'/hf_cfg.h','w').write('''#ifndef HF_TIGHT
#define HF_TIGHT 0
#endif
#ifndef HF_V1SSB
#define HF_V1SSB 0
#endif
#ifndef HF_V1AM
#define HF_V1AM 0
#endif
#ifndef HF_QUALITY
#define HF_QUALITY 0
#endif
#define HF_AVC_GAIN (HF_QUALITY ? 48 : 90)
''')
print('patched')
# one SET_PROPERTY routine instead of four copies
d=rd('driver/cec_si4735.c')
def body(s,head,new):
    a=s.index('\n'+head+'\n{')+1; b=s.index('\n}\n',a)+3; return s[:a]+head+'\n{\n'+new+'\n}\n'+s[b:]
i=d.index('\nvoid sendProperty(uint16_t propertyNumber, uint16_t parameter)')
d=body(d,'void sendSSBModeProperty()','    sendProperty(SSB_MODE, currentSSBMode.raw[1] << 8 | currentSSBMode.raw[0]);')
d=body(d,'void SI4735_setSSBBfo2(int offset)','    if (currentTune == FM_TUNE_FREQ) // Only for AM/SSB mode\n        return;\n    sendProperty(SSB_BFO, offset);')
d=body(d,'void SI4735_setBandwidth(uint8_t AMCHFLT, uint8_t AMPLFLT)','    if (currentTune != AM_TUNE_FREQ || AMCHFLT > 6)\n        return;\n    sendProperty(AM_CHANNEL_FILTER, AMPLFLT << 8 | AMCHFLT);')
wr('driver/cec_si4735.c',d)
