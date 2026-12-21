/* Copyright 2023 Dual Tachyon
 * https://github.com/DualTachyon
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *     http://www.apache.org/licenses/LICENSE-2.0
 *
 *     Unless required by applicable law or agreed to in writing, software
 *     distributed under the License is distributed on an "AS IS" BASIS,
 *     WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 *     See the License for the specific language governing permissions and
 *     limitations under the License.
 */

#include <string.h>
#include <stdlib.h>

#include "../app/dtmf.h"
#include "../app/menu.h"
#include "../bitmaps.h"
#include "../board.h"
#include "../dcs.h"
#include "../driver/backlight.h"
#include "../driver/bk4819.h"
#include "../driver/eeprom.h"
#include "../driver/st7565.h"
#include "../external/printf/printf.h"
#include "../frequencies.h"
#include "../helper/battery.h"
#include "../misc.h"
#include "../settings.h"
#include "helper.h"
#include "inputbox.h"
#include "menu.h"
#include "ui.h"


// Lists of strings a menu value is shown from (t_menu_item.value_list).
enum {
	MENU_VALUES_OFF_ON = 1,
	MENU_VALUES_TXP,
	MENU_VALUES_SFT_D,
	MENU_VALUES_W_N,
	MENU_VALUES_SAVE,
	MENU_VALUES_TOT,
	MENU_VALUES_RXMODE,
	MENU_VALUES_SC_REV,
	MENU_VALUES_MDF,
	MENU_VALUES_PTT_ID,
	MENU_VALUES_PONMSG,
	MENU_VALUES_ROGER,
	MENU_VALUES_RESET,
	MENU_VALUES_F_LOCK,
	MENU_VALUES_BACKLIGHT,
	MENU_VALUES_RX_TX,
	MENU_VALUES_BAT_TXT,
	MENU_VALUES_BATTYP,
	MENU_VALUES_CWKEY,
	MENU_VALUES_MODULATION,
	MENU_VALUES_SIDEFUNCTIONS,
#ifdef ENABLE_LIVE_SEEKMODE_MENU
	MENU_VALUES_LIVESEEK,
#endif
#ifdef ENABLE_CEC_SSTV
	MENU_VALUES_SSTV,
#endif
#ifdef ENABLE_SCRAMBLER
	MENU_VALUES_SCRAMBLER,
#endif
#ifdef ENABLE_VOICE
	MENU_VALUES_VOICE,
#endif
#ifdef ENABLE_ALARM
	MENU_VALUES_AL_MOD,
#endif
#ifdef ENABLE_DTMF_CALLING
	MENU_VALUES_D_RSP,
#endif
	MENU_VALUES_END
};

// Voice IDs are kept in the source but only stored with ENABLE_VOICE.
#ifdef ENABLE_VOICE
	#define MENU_ITEM(name, voice_id, menu_id, value_list) { name, menu_id, value_list, voice_id }
#else
	#define MENU_ITEM(name, voice_id, menu_id, value_list) { name, menu_id, value_list }
#endif

const t_menu_item MenuList[] =
{
//        text,     voice ID,                              menu ID,               list of value strings
	MENU_ITEM("Step",   VOICE_ID_FREQUENCY_STEP,               MENU_STEP,             0),
	
	//KD8CEC MENU
	//VERSION 0.1M
	MENU_ITEM("HFDual", VOICE_ID_INVALID,                      MENU_HFDUALWATCH,      MENU_VALUES_OFF_ON),
	MENU_ITEM("HFDVol", VOICE_ID_INVALID,                      MENU_HFDUALVOL,        0),

#ifdef ENABLE_UINFO_MENU	
	MENU_ITEM("U.Info", VOICE_ID_INVALID,                      MENU_RIGINFO,          0),
#endif	

#ifdef ENABLE_CEC_SSTV
	MENU_ITEM("T.SSTV", VOICE_ID_INVALID,                      MENU_SSTV,             MENU_VALUES_SSTV),	
#endif
	//VERSION 0.1P
	MENU_ITEM("CWTone", VOICE_ID_INVALID,                      MENU_CWTONE,           0),
#ifdef ENABLE_CEC_CWTX	
	MENU_ITEM("CW KEY", VOICE_ID_INVALID,                      MENU_CWKEY,            MENU_VALUES_CWKEY),
	MENU_ITEM("CW Dly", VOICE_ID_INVALID,                      MENU_CWTXDELAY,        0),
	MENU_ITEM("CW WPM", VOICE_ID_INVALID,                      MENU_CWSPEED,          0),
  #ifdef ENABLE_CEC_CW_ADC_MENU
	MENU_ITEM("CW AD1", VOICE_ID_INVALID,                      MENU_CWADC_PAD1_START, 0),
	MENU_ITEM("CW AD2", VOICE_ID_INVALID,                      MENU_CWADC_PAD2_START, 0),
	MENU_ITEM("CW AD3", VOICE_ID_INVALID,                      MENU_CWADC_BOTH_START, 0),
	MENU_ITEM("CW AD4", VOICE_ID_INVALID,                      MENU_CWADC_BOTH_END,   0),
  #endif
#endif
	//END OF KD8CEC MENU

	MENU_ITEM("TxPwr",  VOICE_ID_POWER,                        MENU_TXP,              MENU_VALUES_TXP), // was "TXP"
	MENU_ITEM("RxDCS",  VOICE_ID_DCS,                          MENU_R_DCS,            0), // was "R_DCS"
	MENU_ITEM("RxCTCS", VOICE_ID_CTCSS,                        MENU_R_CTCS,           0), // was "R_CTCS"
	MENU_ITEM("TxDCS",  VOICE_ID_DCS,                          MENU_T_DCS,            0), // was "T_DCS"
	MENU_ITEM("TxCTCS", VOICE_ID_CTCSS,                        MENU_T_CTCS,           0), // was "T_CTCS"
	MENU_ITEM("TxODir", VOICE_ID_TX_OFFSET_FREQUENCY_DIRECTION, MENU_SFT_D,            MENU_VALUES_SFT_D), // was "SFT_D"
	MENU_ITEM("TxOffs", VOICE_ID_TX_OFFSET_FREQUENCY,          MENU_OFFSET,           0), // was "OFFSET"
	MENU_ITEM("W/N",    VOICE_ID_CHANNEL_BANDWIDTH,            MENU_W_N,              MENU_VALUES_W_N),
#ifdef ENABLE_LIVE_SEEKMODE_MENU
	MENU_ITEM("Live.S", VOICE_ID_CHANNEL_BANDWIDTH,            MENU_LIVESEEK,         MENU_VALUES_LIVESEEK), //by KD8CEC
#endif

#ifdef ENABLE_SCRAMBLER
	MENU_ITEM("Scramb", VOICE_ID_SCRAMBLER_ON,                 MENU_SCR,              MENU_VALUES_SCRAMBLER), // was "SCR"
#endif	
#ifdef ENABLE_BCL		
	MENU_ITEM("BusyCL", VOICE_ID_BUSY_LOCKOUT,                 MENU_BCL,              MENU_VALUES_OFF_ON), // was "BCL"
#endif	
	MENU_ITEM("Compnd", VOICE_ID_INVALID,                      MENU_COMPAND,          MENU_VALUES_RX_TX),
	MENU_ITEM("Demodu", VOICE_ID_INVALID,                      MENU_AM,               MENU_VALUES_MODULATION), // was "AM"
	MENU_ITEM("ScAdd1", VOICE_ID_INVALID,                      MENU_S_ADD1,           MENU_VALUES_OFF_ON),
	MENU_ITEM("ScAdd2", VOICE_ID_INVALID,                      MENU_S_ADD2,           MENU_VALUES_OFF_ON),
	MENU_ITEM("ChSave", VOICE_ID_MEMORY_CHANNEL,               MENU_MEM_CH,           0), // was "MEM-CH"
	MENU_ITEM("ChDele", VOICE_ID_DELETE_CHANNEL,               MENU_DEL_CH,           0), // was "DEL-CH"
	MENU_ITEM("ChName", VOICE_ID_INVALID,                      MENU_MEM_NAME,         0),

	MENU_ITEM("SList",  VOICE_ID_INVALID,                      MENU_S_LIST,           0),
	MENU_ITEM("SList1", VOICE_ID_INVALID,                      MENU_SLIST1,           0),
	MENU_ITEM("SList2", VOICE_ID_INVALID,                      MENU_SLIST2,           0),
	MENU_ITEM("ScnRev", VOICE_ID_INVALID,                      MENU_SC_REV,           MENU_VALUES_SC_REV),
#ifdef ENABLE_NOAA
	MENU_ITEM("NOAA-S", VOICE_ID_INVALID,                      MENU_NOAA_S,           MENU_VALUES_OFF_ON),
#endif
	MENU_ITEM("F1Shrt", VOICE_ID_INVALID,                      MENU_F1SHRT,           MENU_VALUES_SIDEFUNCTIONS),
	MENU_ITEM("F1Long", VOICE_ID_INVALID,                      MENU_F1LONG,           MENU_VALUES_SIDEFUNCTIONS),
	MENU_ITEM("F2Shrt", VOICE_ID_INVALID,                      MENU_F2SHRT,           MENU_VALUES_SIDEFUNCTIONS),
	MENU_ITEM("F2Long", VOICE_ID_INVALID,                      MENU_F2LONG,           MENU_VALUES_SIDEFUNCTIONS),
	MENU_ITEM("M Long", VOICE_ID_INVALID,                      MENU_MLONG,            MENU_VALUES_SIDEFUNCTIONS),

#ifdef ENABLE_LOCK_MENU
	MENU_ITEM("KeyLck", VOICE_ID_INVALID,                      MENU_AUTOLK,           0), // was "AUTOLk"
#endif

	MENU_ITEM("TxTOut", VOICE_ID_TRANSMIT_OVER_TIME,           MENU_TOT,              MENU_VALUES_TOT), // was "TOT"
	MENU_ITEM("BatSav", VOICE_ID_SAVE_MODE,                    MENU_SAVE,             MENU_VALUES_SAVE), // was "SAVE"
	MENU_ITEM("Mic",    VOICE_ID_INVALID,                      MENU_MIC,              0),
#ifdef ENABLE_AUDIO_BAR
	MENU_ITEM("MicBar", VOICE_ID_INVALID,                      MENU_MIC_BAR,          MENU_VALUES_OFF_ON),
#endif
	MENU_ITEM("ChDisp", VOICE_ID_INVALID,                      MENU_MDF,              MENU_VALUES_MDF), // was "MDF"
	MENU_ITEM("POnMsg", VOICE_ID_INVALID,                      MENU_PONMSG,           MENU_VALUES_PONMSG),
	MENU_ITEM("BatTxt", VOICE_ID_INVALID,                      MENU_BAT_TXT,          MENU_VALUES_BAT_TXT),
	MENU_ITEM("BackLt", VOICE_ID_INVALID,                      MENU_ABR,              MENU_VALUES_BACKLIGHT), // was "ABR"
	MENU_ITEM("BLMin",  VOICE_ID_INVALID,                      MENU_ABR_MIN,          0),
	MENU_ITEM("BLMax",  VOICE_ID_INVALID,                      MENU_ABR_MAX,          0),
	MENU_ITEM("BltTRX", VOICE_ID_INVALID,                      MENU_ABR_ON_TX_RX,     MENU_VALUES_RX_TX),
	MENU_ITEM("Beep",   VOICE_ID_BEEP_PROMPT,                  MENU_BEEP,             MENU_VALUES_OFF_ON),
#ifdef ENABLE_VOICE
	MENU_ITEM("Voice",  VOICE_ID_VOICE_PROMPT,                 MENU_VOICE,            MENU_VALUES_VOICE),
#endif
	MENU_ITEM("Roger",  VOICE_ID_INVALID,                      MENU_ROGER,            MENU_VALUES_ROGER),
	MENU_ITEM("STE",    VOICE_ID_INVALID,                      MENU_STE,              MENU_VALUES_OFF_ON),
	MENU_ITEM("RP STE", VOICE_ID_INVALID,                      MENU_RP_STE,           0),
	MENU_ITEM("1 Call", VOICE_ID_INVALID,                      MENU_1_CALL,           0),
#ifdef ENABLE_ALARM
	MENU_ITEM("AlarmT", VOICE_ID_INVALID,                      MENU_AL_MOD,           MENU_VALUES_AL_MOD),
#endif
#ifdef ENABLE_DTMF_CALLING
	MENU_ITEM("ANI ID", VOICE_ID_ANI_CODE,                     MENU_ANI_ID,           0),
#endif

#ifdef ENABLE_UPDOWN_CODE
	MENU_ITEM("UPCode", VOICE_ID_INVALID,                      MENU_UPCODE,           0),
	MENU_ITEM("DWCode", VOICE_ID_INVALID,                      MENU_DWCODE,           0),
#endif	
	MENU_ITEM("PTT ID", VOICE_ID_INVALID,                      MENU_PTT_ID,           MENU_VALUES_PTT_ID),
#ifdef ENABLE_DTMF_CALLING
    MENU_ITEM("D Resp", VOICE_ID_INVALID,                      MENU_D_RSP,            MENU_VALUES_D_RSP),
	MENU_ITEM("D Hold", VOICE_ID_INVALID,                      MENU_D_HOLD,           0),
#endif

#ifdef ENABLE_DTMF_RECEIVE
	MENU_ITEM("D ST",   VOICE_ID_INVALID,                      MENU_D_ST,             MENU_VALUES_OFF_ON),
	MENU_ITEM("D Prel", VOICE_ID_INVALID,                      MENU_D_PRE,            0),
	MENU_ITEM("D Live", VOICE_ID_INVALID,                      MENU_D_LIVE_DEC,       MENU_VALUES_OFF_ON), // live DTMF decoder
#endif

#ifdef ENABLE_DTMF_CALLING
	MENU_ITEM("D Decd", VOICE_ID_INVALID,                      MENU_D_DCD,            MENU_VALUES_OFF_ON),
	MENU_ITEM("D List", VOICE_ID_INVALID,                      MENU_D_LIST,           0),
#endif
#ifdef ENABLE_AM_FIX
	MENU_ITEM("AM Fix", VOICE_ID_INVALID,                      MENU_AM_FIX,           MENU_VALUES_OFF_ON),
#endif
#ifdef ENABLE_VOX
	MENU_ITEM("VOX",    VOICE_ID_VOX,                          MENU_VOX,              0),
#endif
	MENU_ITEM("BatVol", VOICE_ID_INVALID,                      MENU_VOL,              0), // was "VOL"
	MENU_ITEM("RxMode", VOICE_ID_DUAL_STANDBY,                 MENU_TDR,              MENU_VALUES_RXMODE),
	MENU_ITEM("Sql",    VOICE_ID_SQUELCH,                      MENU_SQL,              0),

	// hidden menu items from here on
	// enabled if pressing both the PTT and upper side button at power-on
	MENU_ITEM("F Lock", VOICE_ID_INVALID,                      MENU_F_LOCK,           MENU_VALUES_F_LOCK),
	MENU_ITEM("Tx 200", VOICE_ID_INVALID,                      MENU_200TX,            MENU_VALUES_OFF_ON), // was "200TX"

#ifdef ENABLE_HAMBAND_TX_CONTROL	
	MENU_ITEM("Tx1270", VOICE_ID_INVALID,                      MENU_350TX,            MENU_VALUES_OFF_ON), // 1.270Ghz US Style
	MENU_ITEM("Tx 900", VOICE_ID_INVALID,                      MENU_500TX,            MENU_VALUES_OFF_ON), // 900Mhz
	MENU_ITEM("Tx1260", VOICE_ID_INVALID,                      MENU_350EN,            MENU_VALUES_OFF_ON), // 1.260Ghz Asia Style
#else	
	MENU_ITEM("Tx 350", VOICE_ID_INVALID,                      MENU_350TX,            MENU_VALUES_OFF_ON), // was "350TX"
	MENU_ITEM("Tx 500", VOICE_ID_INVALID,                      MENU_500TX,            MENU_VALUES_OFF_ON), // was "500TX"
	MENU_ITEM("350 En", VOICE_ID_INVALID,                      MENU_350EN,            MENU_VALUES_OFF_ON), // was "350EN"
#endif

#ifdef ENABLE_SCRAMBLER
	MENU_ITEM("ScraEn", VOICE_ID_INVALID,                      MENU_SCREN,            MENU_VALUES_OFF_ON), // was "SCREN"
#endif	
#ifdef ENABLE_F_CAL_MENU
	MENU_ITEM("FrCali", VOICE_ID_INVALID,                      MENU_F_CALI,           0), // reference xtal calibration
#endif
	MENU_ITEM("BatCal", VOICE_ID_INVALID,                      MENU_BATCAL,           0), // battery voltage calibration
	MENU_ITEM("BatTyp", VOICE_ID_INVALID,                      MENU_BATTYP,           MENU_VALUES_BATTYP), // battery type 1600/2200mAh
	MENU_ITEM("Reset",  VOICE_ID_INITIALISATION,               MENU_RESET,            MENU_VALUES_RESET), // might be better to move this to the hidden menu items ?

	MENU_ITEM("",       VOICE_ID_INVALID,                      0xff,                  0)  // end of list - DO NOT delete or move this this
};

const uint8_t FIRST_HIDDEN_MENU_ITEM = MENU_F_LOCK;

#ifdef ENABLE_UINFO_MENU
//============ KD8CEC MENU =================
const char gSubMenu_RIGINFO[11][8] =
{
	"MY CALL",
	"MY NAME",
	"MY GRID",
	"GPS LAT",
	"GPS LON",
	"DX CALL",
	"DX NAME",
	//"AprsMSG",
	"RESERVE",
	"SSTV M1",
	"SSTV M2",
	"RESERVE"
};
#endif

#ifdef ENABLE_CEC_SSTV
const char gSubMenu_SSTV[3][4] =
{
	"CQ",
	"QSO",
	"LCD"
};
#endif
/*
#define CW_KEYTYPE_STRAIGHT   0   //EXTERAL STRAIHGT KEY WITH 1 REGISTER
#define CW_KEYTYPE_PADDLE     1   //IAMBIC.A WITH 2 REGISTER
#define CW_KEYTYPE_KEYPAD_ST  2   //KEYPAD STRAIGHT PTT OR MENU KEY BUT TERRIBLE PERFORMANCE JUST TOY I CONCIDER FOR REMOVE THIS MENU
#define CW_KEYTYPE_KEYPAD_PDL 3   //COMBINATION PTT AND MENU KEY
#define CW_KEYTYPE_PC         4   //FOR USING PC PROGRAM AS FLDIGI
*/
const char gSubMenu_CWKEY[5][5] =
{
	"K-PD",
	"K-ST",
	"E-PD",
	"E-ST",
	"+PC",
};

#ifdef ENABLE_LIVE_SEEKMODE_MENU
const char gSubMenu_LIVESEEK[3][6] =
{
	"NONE",
	"LIVE",
	"LIVE+"
};
#endif

//=========================== END OF KD8CEC MENU STRING


const char gSubMenu_TXP[][5] =
{
	"LOW",
	"MID",
	"HIGH"
};

const char gSubMenu_SFT_D[][4] =
{
	"OFF",
	"+",
	"-"
};

const char gSubMenu_W_N[][7] =
{
	"WIDE",
	"NARROW"
};

const char gSubMenu_OFF_ON[][4] =
{
	"OFF",
	"ON"
};

const char gSubMenu_SAVE[][4] =
{
	"OFF",
	"1:1",
	"1:2",
	"1:3",
	"1:4"
};

const char gSubMenu_TOT[][7] =
{
	"30 sec",
	"1 min",
	"2 min",
	"3 min",
	"4 min",
	"5 min",
	"6 min",
	"7 min",
	"8 min",
	"9 min",
	"15 min"
};

const char* const gSubMenu_RXMode[] =
{
	"MAIN\nONLY", 		// TX and RX on main only
	"DUAL RX\nRESPOND", // Watch both and respond
	"CROSS\nBAND", 		// TX on main, RX on secondary
	"MAIN TX\nDUAL RX" 	// always TX on main, but RX on both
};

#ifdef ENABLE_VOICE
	const char gSubMenu_VOICE[][4] =
	{
		"OFF",
		"CHI",
		"ENG"
	};
#endif

const char gSubMenu_SC_REV[][8] =
{
	"TIMEOUT",
	"CARRIER",
	"STOP"
};

const char* const gSubMenu_MDF[] =
{
	"FREQ",
	"CHANNEL\nNUMBER",
	"NAME",
	"NAME\n+\nFREQ"
};


#ifdef ENABLE_ALARM
	const char gSubMenu_AL_MOD[][5] =
	{
		"SITE",
		"TONE"
	};
#endif

#ifdef ENABLE_DTMF_CALLING
const char gSubMenu_D_RSP[][11] =
{
	"DO\nNOTHING",
	"RING",
	"REPLY",
	"BOTH"
};
#endif

const char* const gSubMenu_PTT_ID[] =
{
	"OFF",
	"UP CODE",
	"DOWN CODE",
	"UP+DOWN\nCODE",
	"APOLLO\nQUINDAR"
};

const char gSubMenu_PONMSG[][8] =
{
	"FULL",
	"MESSAGE",
	"VOLTAGE",
	"NONE"
};

const char gSubMenu_ROGER[][6] =
{
	"OFF",
	"ROGER",
	"MDC"
};

const char gSubMenu_RESET[][4] =
{
	"VFO",
	"ALL"
};

const char * const gSubMenu_F_LOCK[] =
{
	"DEFAULT+\n137-174\n400-470",
	"FCC HAM\n144-148\n420-450",
	"CE HAM\n144-146\n430-440",
	"GB HAM\n144-148\n430-440",
	"137-174\n400-430",
	"137-174\n400-438",
	"DISABLE\nALL",
	"UNLOCK\nALL",
};

const char gSubMenu_BACKLIGHT[][7] =
{
	"OFF",
	"5 sec",
	"10 sec",
	"20 sec",
	"1 min",
	"2 min",
	"4 min",
	"ON"
};

const char gSubMenu_RX_TX[][6] =
{
	"OFF",
	"TX",
	"RX",
	"TX/RX"
};

const char gSubMenu_BAT_TXT[][8] =
{
	"NONE",
	"VOLTAGE",
	"PERCENT"
};

const char gSubMenu_BATTYP[][9] =
{
	"1600mAh",
	"2200mAh"
};

#ifdef ENABLE_SCRAMBLER
const char gSubMenu_SCRAMBLER[][7] =
{
	"OFF",
	"2600Hz",
	"2700Hz",
	"2800Hz",
	"2900Hz",
	"3000Hz",
	"3100Hz",
	"3200Hz",
	"3300Hz",
	"3400Hz",
	"3500Hz"
};
#endif

const t_sidefunction gSubMenu_SIDEFUNCTIONS[] =
{
	{"NONE",			ACTION_OPT_NONE},
#ifdef ENABLE_FLASHLIGHT
	{"FLASH\nLIGHT",	ACTION_OPT_FLASHLIGHT},
#endif
	{"POWER",			ACTION_OPT_POWER},
	{"MONITOR",			ACTION_OPT_MONITOR},
	{"SCAN",			ACTION_OPT_SCAN},
#ifdef ENABLE_VOX
	{"VOX",				ACTION_OPT_VOX},
#endif
#ifdef ENABLE_ALARM
	{"ALARM",			ACTION_OPT_ALARM},
#endif
#ifdef ENABLE_FMRADIO
	{"FM RADIO",		ACTION_OPT_FM},
#endif
#ifdef ENABLE_TX1750
	{"1750HZ",			ACTION_OPT_1750},
#endif
	{"LOCK\nKEYPAD",	ACTION_OPT_KEYLOCK},
	{"SWITCH\nVFO",		ACTION_OPT_A_B},
	{"VFO/MR",			ACTION_OPT_VFO_MR},
	{"SWITCH\nDEMODUL",	ACTION_OPT_SWITCH_DEMODUL},
#ifdef ENABLE_BLMIN_TMP_OFF
	{"BLMIN\nTMP OFF",  ACTION_OPT_BLMIN_TMP_OFF}, 		//BackLight Minimum Temporay OFF
#endif
};

const uint8_t gSubMenu_SIDEFUNCTIONS_size = ARRAY_SIZE(gSubMenu_SIDEFUNCTIONS);

// For each MENU_VALUES_* list: where its strings are, and the distance between two
// entries. MENU_VALUES_POINTERS in the distance marks a list whose entries start
// with a pointer to the string rather than holding the string.
#define MENU_VALUES_POINTERS 0x80
#define MENU_VALUES(id, list, pointers) [MENU_VALUES_##id - 1] = (list)
#define MENU_STRIDE(id, list, pointers) [MENU_VALUES_##id - 1] = sizeof((list)[0]) | ((pointers) ? MENU_VALUES_POINTERS : 0)
#define MENU_VALUE_LISTS(X)                       \
	X(OFF_ON,        gSubMenu_OFF_ON,        0), \
	X(TXP,           gSubMenu_TXP,           0), \
	X(SFT_D,         gSubMenu_SFT_D,         0), \
	X(W_N,           gSubMenu_W_N,           0), \
	X(SAVE,          gSubMenu_SAVE,          0), \
	X(TOT,           gSubMenu_TOT,           0), \
	X(RXMODE,        gSubMenu_RXMode,        1), \
	X(SC_REV,        gSubMenu_SC_REV,        0), \
	X(MDF,           gSubMenu_MDF,           1), \
	X(PTT_ID,        gSubMenu_PTT_ID,        1), \
	X(PONMSG,        gSubMenu_PONMSG,        0), \
	X(ROGER,         gSubMenu_ROGER,         0), \
	X(RESET,         gSubMenu_RESET,         0), \
	X(F_LOCK,        gSubMenu_F_LOCK,        1), \
	X(BACKLIGHT,     gSubMenu_BACKLIGHT,     0), \
	X(RX_TX,         gSubMenu_RX_TX,         0), \
	X(BAT_TXT,       gSubMenu_BAT_TXT,       0), \
	X(BATTYP,        gSubMenu_BATTYP,        0), \
	X(CWKEY,         gSubMenu_CWKEY,         0), \
	X(MODULATION,    gModulationStr,         0), \
	X(SIDEFUNCTIONS, gSubMenu_SIDEFUNCTIONS, 1)

static const void * const gMenuValueStrings[MENU_VALUES_END - 1] =
{
	MENU_VALUE_LISTS(MENU_VALUES),
#ifdef ENABLE_LIVE_SEEKMODE_MENU
	MENU_VALUES(LIVESEEK, gSubMenu_LIVESEEK, 0),
#endif
#ifdef ENABLE_CEC_SSTV
	MENU_VALUES(SSTV, gSubMenu_SSTV, 0),
#endif
#ifdef ENABLE_SCRAMBLER
	MENU_VALUES(SCRAMBLER, gSubMenu_SCRAMBLER, 0),
#endif
#ifdef ENABLE_VOICE
	MENU_VALUES(VOICE, gSubMenu_VOICE, 0),
#endif
#ifdef ENABLE_ALARM
	MENU_VALUES(AL_MOD, gSubMenu_AL_MOD, 0),
#endif
#ifdef ENABLE_DTMF_CALLING
	MENU_VALUES(D_RSP, gSubMenu_D_RSP, 0),
#endif
};

static const uint8_t gMenuValueStride[MENU_VALUES_END - 1] =
{
	MENU_VALUE_LISTS(MENU_STRIDE),
#ifdef ENABLE_LIVE_SEEKMODE_MENU
	MENU_STRIDE(LIVESEEK, gSubMenu_LIVESEEK, 0),
#endif
#ifdef ENABLE_CEC_SSTV
	MENU_STRIDE(SSTV, gSubMenu_SSTV, 0),
#endif
#ifdef ENABLE_SCRAMBLER
	MENU_STRIDE(SCRAMBLER, gSubMenu_SCRAMBLER, 0),
#endif
#ifdef ENABLE_VOICE
	MENU_STRIDE(VOICE, gSubMenu_VOICE, 0),
#endif
#ifdef ENABLE_ALARM
	MENU_STRIDE(AL_MOD, gSubMenu_AL_MOD, 0),
#endif
#ifdef ENABLE_DTMF_CALLING
	MENU_STRIDE(D_RSP, gSubMenu_D_RSP, 0),
#endif
};

// Entry Index of the MENU_VALUES_* list List.
static const char *UI_MenuValueString(uint8_t List, int32_t Index)
{
	const uint8_t stride = gMenuValueStride[List - 1];
	const char *p = (const char *)gMenuValueStrings[List - 1] + (int32_t)(stride & ~MENU_VALUES_POINTERS) * Index;
	return (stride & MENU_VALUES_POINTERS) ? *(const char * const *)p : p;
}

bool    gIsInSubMenu;
uint8_t gMenuCursor;
int UI_MENU_GetCurrentMenuId() {
	if(gMenuCursor < ARRAY_SIZE(MenuList))
		return MenuList[gMenuCursor].menu_id;

	return MenuList[ARRAY_SIZE(MenuList)-1].menu_id;
}

uint8_t UI_MENU_GetMenuIdx(uint8_t id)
{
	for(uint8_t i = 0; i < ARRAY_SIZE(MenuList); i++)
		if(MenuList[i].menu_id == id)
			return i;
	return 0;
}

int32_t gSubMenuSelection;

// edit box
char    edit_original[17]; // a copy of the text before editing so that we can easily test for changes/difference
char    edit[17];
int     edit_index;

void UI_DisplayMenu(void)
{
	const unsigned int menu_list_width = 6; // max no. of characters on the menu list (left side)
	const unsigned int menu_item_x1    = (8 * menu_list_width) + 2;
	const unsigned int menu_item_x2    = LCD_WIDTH - 1;
	unsigned int       i;
	char               String[64];  // bigger cuz we can now do multi-line in one string (use '\n' char)

#ifdef ENABLE_DTMF_CALLING
	char               Contact[16];
#endif

	UI_DisplayClear();

#ifndef ENABLE_CUSTOM_MENU_LAYOUT
		// original menu layout
	for (i = 0; i < 3; i++)
		if (gMenuCursor > 0 || i > 0)
			if ((gMenuListCount - 1) != gMenuCursor || i != 2)
				UI_PrintString(MenuList[gMenuCursor + i - 1].name, 0, 0, i * 2, 8);
				//UI_PrintString(MenuList[gMenuCursor + i - 1].name, 3, 200 + 6, i * 2, 8);	//for reduce memory not use null(end of string)
				//test source code is 3, 200+6, so not apply release code, todo : check effect reduce memory , todo:kd8cec ianlee

	// invert the current menu list item pixels
	for (i = 0; i < (8 * menu_list_width); i++)
	{
		gFrameBuffer[2][i] ^= 0xFF;
		gFrameBuffer[3][i] ^= 0xFF;
	}

	// draw vertical separating dotted line
	for (i = 0; i < 7; i++)
		gFrameBuffer[i][(8 * menu_list_width) + 1] = 0xAA;

	// draw the little sub-menu triangle marker
	if (gIsInSubMenu)
		memcpy(gFrameBuffer[0] + (8 * menu_list_width) + 1, BITMAP_CurrentIndicator, sizeof(BITMAP_CurrentIndicator));

	// draw the menu index number/count
	sprintf(String, "%2u.%u", 1 + gMenuCursor, gMenuListCount);

	UI_PrintStringSmallNormal(String, 2, 0, 6);

#else
	{	// new menu layout .. experimental & unfinished
		const int menu_index = gMenuCursor;  // current selected menu item
		i = 1;

		if (!gIsInSubMenu) {
			while (i < 2)
			{	// leading menu items - small text
				const int k = menu_index + i - 2;
				if (k < 0)
					UI_PrintStringSmallNormal(MenuList[gMenuListCount + k].name, 0, 0, i);  // wrap-a-round
				else if (k >= 0 && k < (int)gMenuListCount)
					UI_PrintStringSmallNormal(MenuList[k].name, 0, 0, i);
				i++;
			}

			// current menu item - keep big n fat
			if (menu_index >= 0 && menu_index < (int)gMenuListCount)
				UI_PrintString(MenuList[menu_index].name, 0, 0, 2, 8);
			i++;

			while (i < 4)
			{	// trailing menu item - small text
				const int k = menu_index + i - 2;
				if (k >= 0 && k < (int)gMenuListCount)
					UI_PrintStringSmallNormal(MenuList[k].name, 0, 0, 1 + i);
				else if (k >= (int)gMenuListCount)
					UI_PrintStringSmallNormal(MenuList[gMenuListCount - k].name, 0, 0, 1 + i);  // wrap-a-round
				i++;
			}

			// draw the menu index number/count
			sprintf(String, "%2u.%u", 1 + gMenuCursor, gMenuListCount);
			UI_PrintStringSmallNormal(String, 2, 0, 6);
		}
		else if (menu_index >= 0 && menu_index < (int)gMenuListCount)
		{	// current menu item
//			strcat(String, ":");
			UI_PrintString(MenuList[menu_index].name, 0, 0, 0, 8);
//			UI_PrintStringSmallNormal(String, 0, 0, 0);
		}
	}
#endif

	// **************

	memset(String, 0, sizeof(String));

	bool already_printed = false;

	/* Brightness is set to max in some entries of this menu. Return it to the configured brightness
	   level the "next" time we enter here.I.e., when we move from one menu to another.
	   It also has to be set back to max when pressing the Exit key. */

	BACKLIGHT_TurnOn();

	{	// values shown from a list of strings; the cases below only add to these
		const t_menu_item *pItem = &MenuList[(gMenuCursor < ARRAY_SIZE(MenuList)) ? gMenuCursor : ARRAY_SIZE(MenuList) - 1];
		if (pItem->value_list)
			strcpy(String, UI_MenuValueString(pItem->value_list, gSubMenuSelection));
	}

	switch (UI_MENU_GetCurrentMenuId())
	{
		case MENU_SQL:
		case MENU_HFDUALVOL:
			sprintf(String, "%d", gSubMenuSelection);
			break;
		
//================== KD8CEC MENU
//VERSION 0.1C

//VERSION 0.1M
//VERSION 0.1P
		case MENU_CWSPEED:
			sprintf(String, "%u WPM", gSubMenuSelection);
			break;

		
		case MENU_CWTONE:	//ICOM, YAESU ABOUT MAX 1000Khz
			sprintf(String, "%u Hz", gSubMenuSelection * 10);
			break;

		case MENU_CWTXDELAY:	// * 100 MILISEC 1 : 100ms, 10: 1s, 100 : 10s
			sprintf(String, "%u ms", gSubMenuSelection * 100);
			break;

#ifdef ENABLE_CEC_CW_ADC_MENU
		case MENU_CWADC_PAD1_START : 	//,	//uint16_t CWKKEY_DIT_AdcFrom  = 3390;  //[EEPROM]
		case MENU_CWADC_PAD2_START :	//uint16_t CWKKEY_DAH_AdcFrom  = 3580;  //[EEPROM]
		case MENU_CWADC_BOTH_START :	//uint16_t CWKKEY_BOTH_AdcFrom = 3680;  //[EEPROM]
		case MENU_CWADC_BOTH_END   : 	//uint16_t CWKKEY_BOTH_AdcTo   = 3750;  //[EEPROM]
			sprintf(String, "%u", gSubMenuSelection * 10);
			break;
#endif

//====================== END OF KD8CEC MENU


		case MENU_MIC:
			{	// display the mic gain in actual dB rather than just an index number
				const uint8_t mic = gMicGain_dB2[gSubMenuSelection];
				sprintf(String, "+%u.%01udB", mic / 2, mic % 2);
			}
			break;


		case MENU_STEP: {
			uint16_t step = gStepFrequencyTable[FREQUENCY_GetStepIdxFromSortedIdx(gSubMenuSelection)];
			sprintf(String, "%d.%02ukHz", step / 100, step % 100);
			break;
		}


		case MENU_R_DCS:
		case MENU_T_DCS:
			if (gSubMenuSelection == 0)
				strcpy(String, "OFF");
			else if (gSubMenuSelection < 105)
				sprintf(String, "D%03oN", DCS_Options[gSubMenuSelection -   1]);
			else
				sprintf(String, "D%03oI", DCS_Options[gSubMenuSelection - 105]);
			break;

		case MENU_R_CTCS:
		case MENU_T_CTCS:
		{
			if (gSubMenuSelection == 0)
				strcpy(String, "OFF");
			else
				sprintf(String, "%u.%uHz", CTCSS_Options[gSubMenuSelection - 1] / 10, CTCSS_Options[gSubMenuSelection - 1] % 10);
			break;
		}


		case MENU_OFFSET:
			if (!gIsInSubMenu || gInputBoxIndex == 0)
			{
				sprintf(String, "%3d.%05u", gSubMenuSelection / 100000, abs(gSubMenuSelection) % 100000);
				UI_PrintString(String, menu_item_x1, menu_item_x2, 1, 8);
			}
			else
			{
				const char * ascii = INPUTBOX_GetAscii();
				sprintf(String, "%.3s.%.3s  ",ascii, ascii + 3);
				UI_PrintString(String, menu_item_x1, menu_item_x2, 1, 8);
			}

			UI_PrintString("MHz",  menu_item_x1, menu_item_x2, 3, 8);

			already_printed = true;
			break;


#ifdef ENABLE_SCRAMBLER
		case MENU_SCR:
			#if 1
				if (gSubMenuSelection > 0 && gSetting_ScrambleEnable)
					BK4819_EnableScramble(gSubMenuSelection - 1);
				else
					BK4819_DisableScramble();
			#endif
			break;
#endif
		#ifdef ENABLE_VOX
			case MENU_VOX:
				if (gSubMenuSelection == 0)
					strcpy(String, "OFF");
				else
					sprintf(String, "%d", gSubMenuSelection);
				break;
		#endif

		case MENU_ABR:
			if(BACKLIGHT_GetBrightness() < 4)
				BACKLIGHT_SetBrightness(4);
			break;

		case MENU_ABR_MIN:
		case MENU_ABR_MAX:
			sprintf(String, "%d", gSubMenuSelection);
			if(gIsInSubMenu)
				BACKLIGHT_SetBrightness(gSubMenuSelection);
			else if(BACKLIGHT_GetBrightness() < 4)
				BACKLIGHT_SetBrightness(4);
			break;


#ifdef ENABLE_LOCK_MENU
		case MENU_AUTOLK:
			strcpy(String, (gSubMenuSelection == 0) ? "OFF" : "AUTO");
			break;
#endif



		case MENU_MEM_CH:
		case MENU_1_CALL:
		case MENU_DEL_CH:
		{
			const bool valid = RADIO_CheckValidChannel(gSubMenuSelection, false, 0);

			UI_GenerateChannelStringEx(String, valid, gSubMenuSelection);
			UI_PrintString(String, menu_item_x1, menu_item_x2, 0, 8);

			if (valid && !gAskForConfirmation)
			{	// show the frequency so that the user knows the channels frequency
				const uint32_t frequency = SETTINGS_FetchChannelFrequency(gSubMenuSelection);
				sprintf(String, "%u.%05u", frequency / 100000, frequency % 100000);
				UI_PrintString(String, menu_item_x1, menu_item_x2, 4, 8);
			}

			SETTINGS_FetchChannelName(String, gSubMenuSelection);
			UI_PrintString(String[0] ? String : "--", menu_item_x1, menu_item_x2, 2, 8);
			already_printed = true;
			break;
		}

#ifdef ENABLE_UINFO_MENU
		case MENU_RIGINFO:
#endif		
		case MENU_MEM_NAME:
		{
			const bool valid = RADIO_CheckValidChannel(gSubMenuSelection, false, 0);
			
#ifdef ENABLE_UINFO_MENU			
			if (UI_MENU_GetCurrentMenuId() == MENU_RIGINFO)
			{
				if (gSubMenuSelection >= RIGINFO_CWFIRST && gSubMenuSelection <= RIGINFO_CWLAST )
					sprintf(String, "CW MSG %d", gSubMenuSelection - RIGINFO_CWFIRST);
				else
					sprintf(String, "%s", gSubMenu_RIGINFO[gSubMenuSelection - RIGINFO_FIRST]);
			}
			else
#endif			
				UI_GenerateChannelStringEx(String, valid, gSubMenuSelection);

			UI_PrintString(String, menu_item_x1, menu_item_x2, 0, 8);

			if (valid)
			{
				const uint32_t frequency = SETTINGS_FetchChannelFrequency(gSubMenuSelection);

				if (!gIsInSubMenu || edit_index < 0)
				{	// show the channel name
					SETTINGS_FetchChannelName(String, gSubMenuSelection);
					char *pPrintStr = String[0] ? String : "--";
					UI_PrintString(pPrintStr, menu_item_x1, menu_item_x2, 2, 8);
				}
				else
				{	// show the channel name being edited
					UI_PrintString(edit, menu_item_x1, 0, 2, 8);
					if (edit_index < 10)
						UI_PrintString("^", menu_item_x1 + (8 * edit_index), 0, 4, 8);  // show the cursor
				}

				if (!gAskForConfirmation 
#ifdef ENABLE_UINFO_MENU				
				&& UI_MENU_GetCurrentMenuId() != MENU_RIGINFO
#endif				
				)
				{	// show the frequency so that the user knows the channels frequency
					sprintf(String, "%u.%05u", frequency / 100000, frequency % 100000);
					UI_PrintString(String, menu_item_x1, menu_item_x2, 4 + (gIsInSubMenu && edit_index >= 0), 8);
				}
			}

			already_printed = true;
			break;
		}







		case MENU_RP_STE:
			if (gSubMenuSelection == 0)
				strcpy(String, "OFF");
			else
				sprintf(String, "%d*100ms", gSubMenuSelection);
			break;

		case MENU_S_LIST:
			if (gSubMenuSelection < 2)
				sprintf(String, "LIST%u", 1 + gSubMenuSelection);
			else
				strcpy(String, "ALL");
			break;


#ifdef ENABLE_DTMF_CALLING
		case MENU_ANI_ID:
			strcpy(String, gEeprom.ANI_DTMF_ID);
			break;
#endif
#ifdef ENABLE_UPDOWN_CODE
		case MENU_UPCODE:
			sprintf(String, "%.8s\n%.8s", gEeprom.DTMF_UP_CODE, gEeprom.DTMF_UP_CODE + 8);
			break;

		case MENU_DWCODE:
			sprintf(String, "%.8s\n%.8s", gEeprom.DTMF_DOWN_CODE, gEeprom.DTMF_DOWN_CODE + 8);
			break;
#endif
#ifdef ENABLE_DTMF_CALLING

		case MENU_D_HOLD:
			sprintf(String, "%ds", gSubMenuSelection);
			break;
#endif

#ifdef ENABLE_DTMF_RECEIVE
		case MENU_D_PRE:
			sprintf(String, "%d*10ms", gSubMenuSelection);
			break;
#endif


#ifdef ENABLE_DTMF_CALLING
		case MENU_D_LIST:
			gIsDtmfContactValid = DTMF_GetContact((int)gSubMenuSelection - 1, Contact);
			if (!gIsDtmfContactValid)
				strcpy(String, "NULL");
			else
				memcpy(String, Contact, 8);
			break;
#endif



		case MENU_VOL:
			sprintf(String, "%u.%02uV\n%u%%",
				gBatteryVoltageAverage / 100, gBatteryVoltageAverage % 100,
				BATTERY_VoltsToPercent(gBatteryVoltageAverage));
			break;


#ifdef ENABLE_10TIME_TRY_UNALL_LOCK
		case MENU_F_LOCK:
			if(!gIsInSubMenu && gUnlockAllTxConfCnt>0 && gUnlockAllTxConfCnt<10)
				strcpy(String, "READ\nMANUAL");
			break;
#endif

		#ifdef ENABLE_F_CAL_MENU
			case MENU_F_CALI:
				{
					const uint32_t value   = 22656 + gSubMenuSelection;
					const uint32_t xtal_Hz = (0x4f0000u + value) * 5;

					writeXtalFreqCal(gSubMenuSelection, false);

					sprintf(String, "%d\n%u.%06u\nMHz",
						gSubMenuSelection,
						xtal_Hz / 1000000, xtal_Hz % 1000000);
				}
				break;
		#endif

		case MENU_BATCAL:
		{
			const uint16_t vol = (uint32_t)gBatteryVoltageAverage * gBatteryCalibration[3] / gSubMenuSelection;
			sprintf(String, "%u.%02uV\n%u", vol / 100, vol % 100, gSubMenuSelection);
			break;
		}



	}

	if (!already_printed)
	{	// we now do multi-line text in a single string

		unsigned int y;
		unsigned int lines = 1;
		unsigned int len   = strlen(String);
		bool         small = false;

		if (len > 0)
		{
			// count number of lines
			for (i = 0; i < len; i++)
			{
				if (String[i] == '\n' && i < (len - 1))
				{	// found new line char
					lines++;
					String[i] = 0;  // null terminate the line
				}
			}

			if (lines > 3)
			{	// use small text
				small = true;
				if (lines > 7)
					lines = 7;
			}

			// center vertically'ish
			if (small)
				y = 3 - ((lines + 0) / 2);  // untested
			else
				y = 2 - ((lines + 0) / 2);

			// draw the text lines
			for (i = 0; i < len && lines > 0; lines--)
			{
				if (small)
					UI_PrintStringSmallNormal(String + i, menu_item_x1, menu_item_x2, y);
				else
					UI_PrintString(String + i, menu_item_x1, menu_item_x2, y, 8);

				// look for start of next line
				while (i < len && String[i] >= 32)
					i++;

				// hop over the null term char(s)
				while (i < len && String[i] < 32)
					i++;

				y += small ? 1 : 2;
			}
		}
	}

	if (UI_MENU_GetCurrentMenuId() == MENU_SLIST1 || UI_MENU_GetCurrentMenuId() == MENU_SLIST2)
	{
		i = (UI_MENU_GetCurrentMenuId() == MENU_SLIST1) ? 0 : 1;
		char *pPrintStr = String;

		if (gSubMenuSelection < 0) {
			pPrintStr = "NULL";
		} else {
			UI_GenerateChannelStringEx(String, true, gSubMenuSelection);
			pPrintStr = String;
		}

		// channel number
		UI_PrintString(pPrintStr, menu_item_x1, menu_item_x2, 0, 8);

		SETTINGS_FetchChannelName(String, gSubMenuSelection);
		pPrintStr = String[0] ? String : "--";

		// channel name and scan-list
		if (gSubMenuSelection < 0 || !gEeprom.SCAN_LIST_ENABLED[i]) {
			UI_PrintString(pPrintStr, menu_item_x1, menu_item_x2, 2, 8);
		} else {
			UI_PrintStringSmallNormal(pPrintStr, menu_item_x1, menu_item_x2, 2);

			if (IS_MR_CHANNEL(gEeprom.SCANLIST_PRIORITY_CH1[i])) {
				sprintf(String, "PRI%d:%u", 1, gEeprom.SCANLIST_PRIORITY_CH1[i] + 1);
				UI_PrintString(String, menu_item_x1, menu_item_x2, 3, 8);
			}

			if (IS_MR_CHANNEL(gEeprom.SCANLIST_PRIORITY_CH2[i])) {
				sprintf(String, "PRI%d:%u", 2, gEeprom.SCANLIST_PRIORITY_CH2[i] + 1);
				UI_PrintString(String, menu_item_x1, menu_item_x2, 5, 8);
			}
		}
	}

	if ((UI_MENU_GetCurrentMenuId() == MENU_R_CTCS || UI_MENU_GetCurrentMenuId() == MENU_R_DCS) && gCssBackgroundScan)
		UI_PrintString("SCAN", menu_item_x1, menu_item_x2, 4, 8);

#ifdef ENABLE_DTMF_CALLING
	if (UI_MENU_GetCurrentMenuId() == MENU_D_LIST && gIsDtmfContactValid) {
		Contact[11] = 0;
		memcpy(&gDTMF_ID, Contact + 8, 4);
		sprintf(String, "ID:%4s", gDTMF_ID);
		UI_PrintString(String, menu_item_x1, menu_item_x2, 4, 8);
	}
#endif

	if (UI_MENU_GetCurrentMenuId() == MENU_R_CTCS ||
	    UI_MENU_GetCurrentMenuId() == MENU_T_CTCS ||
	    UI_MENU_GetCurrentMenuId() == MENU_R_DCS  ||
	    UI_MENU_GetCurrentMenuId() == MENU_T_DCS
#ifdef ENABLE_DTMF_CALLING
	    || UI_MENU_GetCurrentMenuId() == MENU_D_LIST
#endif
	) {
		sprintf(String, "%2d", gSubMenuSelection);
		UI_PrintStringSmallNormal(String, 105, 0, 0);
	}

	if ((UI_MENU_GetCurrentMenuId() == MENU_RESET    ||
	     UI_MENU_GetCurrentMenuId() == MENU_MEM_CH   ||
	     UI_MENU_GetCurrentMenuId() == MENU_MEM_NAME ||

#ifdef ENABLE_UINFO_MENU
		 UI_MENU_GetCurrentMenuId() == MENU_RIGINFO ||
#endif
	     UI_MENU_GetCurrentMenuId() == MENU_DEL_CH) && gAskForConfirmation)
	{	// display confirmation
		char *pPrintStr = (gAskForConfirmation == 1) ? "SURE?" : "WAIT!";
		UI_PrintString(pPrintStr, menu_item_x1, menu_item_x2, 5, 8);
	}

	ST7565_BlitFullScreen();
}
