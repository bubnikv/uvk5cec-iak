# TODO: SI4732 HF receiver improvements

Result of reviewing about 30 other SI4732/SI4735 projects, the chip documentation and our
own HF code. Nothing here is implemented in the firmware yet, and **nothing has been tested
on a radio**.

How sure each statement is:

- **[sim]** seen on a simulated SI4732 on the PC, running our real `cec_radio.c`
- **[size]** compiled and measured (xPack GCC 13.3.1-1.1, full default build)
- **[doc]** from Skyworks AN332 or the SSB patch guide
- **[code]** read in our code or in another project, not run
- **[try]** a guess that only a radio can confirm

## 1. Limits to keep in mind

- Flash limit 61,440 B. Today's build is 61,092 B (348 B free), RAM 2,800 B of 16 KB.
- The 8 KB EEPROM is fully allocated; new settings must fit into unused bits or bytes
  (`SI4735_ROM2` has 8 unused bytes).
- Never drive PC3: the HF connector sits on the old flashlight pin.
- Keep all CW features. No SSTV.
- Our main files: `cec_radio.c` (screen, keys, modes), `driver/cec_si4735.c` (chip driver).
- Prototype and test scripts: `doc/hf-prototype/` (see section 9).

## 2. Flash budget

Stage 1 (continuous tuning + audio quality + compact patch format) is 61,348 B, 92 B free
[size]. Cost of each idea on top of it, measured one at a time [size]:

| Idea | Bytes | Section |
|---|---:|---|
| Bug fixes (FM exit, band list, range check) | 96 | 3 |
| First keypad digit counts | 4 | 3 |
| Driver can't hang when the chip doesn't answer | 28 | 3 |
| Live S-meter, every 500 ms | 16 | 6 |
| 9 kHz step (replaces 50 kHz) | 0 | 6 |
| CW pitch follows the 0.5 kHz filter | 20 | 5 |
| CW on the other sideband (CWR) | 8 | 5 |
| Synchronous AM | 92 | 5 |
| Automatic antenna capacitor below 1.8 MHz | 16 | 7 |
| FM 50 us de-emphasis | 12 | 5 |
| AM 50 us de-emphasis | 12 | 5 |
| AGC slow/normal | -52 | 5 |
| Seek in AM/FM | 212 | 6 |
| Battery percentage on the HF screen | 56 | 6 |
| Automatic attenuation on strong AM signals | 180 | 5 |
| SNR squelch | 104 | 6 |
| BK4819 asleep while the HF screen is open | 12 | 7 |
| Crystal calibration that scales with frequency | 20 | 6 |
| Jump through stored channels below 30 MHz | 140 | 6 |

Costs don't add up exactly (link-time optimization). Packages measured together [size]:

| Package | Flash | Free |
|---|---:|---:|
| Stage 1 | 61,348 | 92 |
| **A:** stage 1 + fixes, first digit, no hang, live meter, antenna capacitor, BK4819 sleep, CW pitch | 61,540 | **-100** |
| A + FM 50 us, 9 kHz step, scaled calibration | 61,572 | **-132** |
| **B:** the line above + sync AM, battery, seek, with `ENABLE_AM_FIX=0` | 61,244 | 196 |
| B + AGC slow, channel jump, squelch | 61,568 | **-128** |
| **C:** package A + FM 50 us, 9 kHz step, scaled calibration, with the V1 SSB patch, `ENABLE_AM_FIX=0 ENABLE_RSSI_BAR=0 ENABLE_AUDIO_BAR=0` | 61,392 | 48 |
| V1 SSB patch and every idea in the B rows; as C, also without scan ranges and F-cal | 61,680 | **-240** |

What can be switched off: `ENABLE_AM_FIX` about 664 B, `ENABLE_AUDIO_BAR` 376,
`ENABLE_SCAN_RANGES` 308, `ENABLE_RSSI_BAR` 228-256, `ENABLE_F_CAL_MENU` 152,
`ENABLE_CEC_CW_EXTKEY` 644-724. AM fix only concerns AM on the BK4819 (airband), not HF.

**Decision needed first:** package A doesn't fit in the default build. Either give up AM fix
(recommended: package B, all CW stays) or find another 100-130 B.

## 3. First: bugs in the current code

- [ ] **Side keys in FM leave the HF screen** [sim]. `if (NowMode == 0) return;` in
  `CEC_Radio_Work()` (a blog reader reports the same on a radio with v0.41) returns without saving and without turning volume and audio path off.
  Fix: ignore the band function in FM instead of returning. Same for a band index below 0.
- [ ] **Opening the band list (key 0) in FM overwrites a short-wave band memory** [sim].
  97.00 MHz (9700) was stored as the frequency of the 35 m band, and EXIT saved it to EEPROM
  `0x0E50`. Fix: skip the store in FM and when the index is negative.
- [ ] **`CEC_Radio_DrawScreen()` writes 26 bytes into `tmpBuff[16]`** [code]. Use 32.
  Costs no flash.
- [ ] **In AM the bandwidth and attenuator keys do nothing** although the display changes
  [sim]. AM stays at the chip's 2 kHz filter. Fixed by `ApplyAudio()` in section 4.
  Caution: the stored AGC setting then takes effect for the first time. In the simulation it
  came up as "AGC off, attenuation 0". Check the default; it should be AGC on.
- [ ] **First keypad digit is dropped**, and 0, 1 and 4 can't open the entry field [sim].
  Fix for the drop: `inputIndex = 1; arFreq[0] = chkKey + '0';`. Keys 1/4 stay fine tuning.
- [ ] **No range check on keypad entry** [sim]. Harmless today, the chip refuses the value.
  Accept 150-30000 kHz, or 6400-10800 in FM.
- [ ] **`waitToSend()` and `SI4735_getStatus()` can loop forever** when the chip doesn't answer
  [code]. Limit to 2000 x 300 us (600 ms, since POWER_UP may take 500 ms) and 3 status retries.
  Also `Wire_Read()` returns 0xFF when nothing was received, which looks like "ready".
  The same retry-while-`ERR` loop is in `getFirmware()` and `queryLibraryId()`, and 0xFF has
  the `ERR` bit set, so without a chip these two never return [code]. `getFirmware()` runs
  right after the "Wait" screen in `SI4735_setup1()`: this matches the "freezes on Wait"
  reports (issues 67, 71). Limit their retries too, check the address ACK that
  `I2C_Write()` already returns, and show "SI4732 not found" instead of hanging.
- [ ] **A frequency read of 0 is stored** [code]. `CEC_Radio_DrawScreen()` copies the value
  read back from the chip into `CurrentAMFreq` / `CurrentFMFreq`. A 0 (chip not ready,
  bad reset line) becomes 150 kHz or 70.00 MHz at the next mode change, because
  `SI4735_setAM()` / `SI4735_setFM()` replace an out-of-range start frequency with the band
  minimum. This matches issue 72 ("shows 0, then 70 MHz after a key"). Ignore a read of 0
  and keep the last good value.
- [ ] **Both side keys raise the attenuation** (issue 66) [code]: the LNA function cycles
  0, 1, 5, 15, 26, AGC on, whichever side key is pressed (comment "same changed by any key").
  SIDE2 should go the other way.
- [ ] **The step label is wrong by a factor of 10 in FM** [code]: FM frequencies are in
  10 kHz units, but `STEP:%5dKhz` prints `currentStep` as kHz (100 kHz shows as "10Khz").
- [ ] UP/DOWN near the band edge with a large step: the chip refuses the frequency instead of
  wrapping [sim]: from 29,995 kHz with a 10 kHz step it stays put.
- [ ] Label "Khz" should be "kHz".

## 4. Stage 1: continuous tuning without muting

Problem [sim, and a v0.41 user reports gaps in the sound while adjusting the BFO]: every key press retunes the chip (`SetSSBConfig()` calls
`SI4735_setTuneFrequencyAntennaCapacitor(1)`), UP/DOWN retune twice, and every retune mutes.
Holding UP for 2 s gives 6 steps and 12 retunes. The prototype gives 79 steps and 0 retunes,
and one step takes about 10 ms instead of 260.

Idea: keep the chip on a 24 kHz grid and move only the BFO (`SSB_BFO`, no mute) within
+-14 kHz. The overlap prevents retuning back and forth at a grid boundary. ats-mini, NOVA and
RESONIK do the same with a 28 kHz grid. A PC check of 28.9 million tuning steps found no error.

```c
static uint32_t dialHz;  // SSB/CW frequency on the display
static const uint32_t stepsSSB[] = {10, 50, 100, 500, 1000, 10000, 100000};
#define BFO_LIMIT 14000
#define GRID_KHZ  24
#define IS_SSB (NowMode >= MODE_LSB)

static uint16_t GridKhz(uint32_t hz)
{
	uint16_t k = (hz + GRID_KHZ * 500) / (GRID_KHZ * 1000) * GRID_KHZ;
	return k < 150 ? 150 : k > 30000 ? 30000 : k;
}

static void ApplyBfo(void)  // a positive BFO lowers the received frequency
{
	SI4735_setSSBBfo2((int32_t)currentWorkFrequency * 1000 - (int32_t)dialHz
		- currentBFO - (NowMode == MODE_CW ? CW_Tone * 10 : 0));
}

static void TuneHz(uint32_t hz)
{
	if (hz < 150000) hz = 30000000;
	else if (hz > 30000000) hz = 150000;
	dialHz = hz;
	const int32_t offset = (int32_t)hz - (int32_t)currentWorkFrequency * 1000;
	if (offset > BFO_LIMIT || offset < -BFO_LIMIT) {
		SI4735_setFrequency(GridKhz(hz));
		ApplyAgc();	// the chip turns its AGC back on after a retune
	}
	ApplyBfo();
}

// After a mode or setting change only, not after every key
static void ApplyAudio(void)
{
	SI4735_setAvcAmMaxGain(48);
	if (NowMode == MODE_FM) return;
	setAmSoftMuteMaxAttenuation(0);
	ApplyAgc();
	if (NowMode == MODE_AM) { SI4735_setBandwidth(bandwidthIdxAM, 1); return; }
	currentSSBMode.param.AVCEN = 1;
	currentSSBMode.param.SBCUTFLT = !(bandwidthIdx == 0 || bandwidthIdx >= 4);
	SI4735_setSSBAudioBandwidth(bandwidthIdx);
}
```

- [ ] Move `cec_radio.c` to the code above (`doc/hf-prototype/proto.py` does it on a copy).
- [ ] UP/DOWN act at once, repeat after 250 ms, then every 20 ms while held; redraw the
  screen every 8th step. Keys 1/4 tune by 10 Hz.
- [ ] Show the 10 Hz digits (small font at 105, 9); "BFO" becomes a calibration offset.
- [ ] Enter SSB with one tune instead of three.
- [ ] Store the AM bandwidth in the high four bits of the bandwidth byte.
- [ ] Store the patch in the compact format (`patch_tight.h`) and poll the chip after each row
  instead of waiting a fixed 300 us. Saves 300 B, and SSB starts faster.
- [ ] Fold `sendSSBModeProperty()`, `SI4735_setSSBBfo2()` and `SI4735_setBandwidth()` into
  `sendProperty()`. Saves about 170 B.
- [ ] Later: speed up the longer a key is held; round to the step on the first press.

## 5. Modes, filters, gain

**Synchronous AM** (new mode, 92 B) [doc, sim for the values sent]
- [ ] Same SSB patch, `SSB_MODE` with `DSP_AFCDIS = 0` and `AVC_DIVIDER = 3`; 0x1312 for USB,
  2.2-3 kHz class filter. BFO must be 0 while AFC is on, so tune in whole kHz
  (armegia's ats-mini branch reports a stable pitch with 1 kHz detuning on 954 kHz).
- [ ] The prototype retunes on each 10 Hz step without moving. Use a 1 kHz minimum step here.
- [ ] Test with the stock patch first: the V1 patch is reported to drift with AFC on. Others
  reload the patch when switching; check whether that is needed.

**CW**
- [ ] The 0.5 kHz filter passes 250-750 Hz [doc], and our pitch is 700 Hz, right at its edge.
  Use 500 Hz with that filter, or a separate receive pitch. `CW_Tone` is also the transmit
  sidetone, so don't change it. The 1 kHz filter (500-1500 Hz) is fine with 700.
- [ ] CWR: receive CW on the upper sideband to get away from interference. Tune with +tone.

**SSB sound**
- [ ] AVC on, maximum gain 48 (today off and 90; a v0.41 user also recommends 48 dB), soft mute 0. In `ApplyAudio()` already.
- [ ] Try soft mute based on SNR (`SMUTESEL`), and AVC gains between 40 and 60 [try].
- [ ] AGC slow/normal: 0x3701 = 96/24, 0x3703 = 248/140 (rate about 5600/value dB/s). AN332
  lists these mostly for Si474x: read them back to see whether the SI4732 takes them [try].
  The values are sent as intended [sim].
- [ ] Check whether ATT 1/5/15/26 work in SSB at all. G8PTN says the patch only knows AGC
  on/off; the guide says index 0-37 [try].

**AM**
- [ ] Filters 6, 4, 3, 2.5, 2, 1.8, 1 kHz: property 0x3102 values 0, 1, 2, 6, 3, 5, 4. Bit 8
  adds the 100 Hz mains-hum filter. The prototype cycles in chip order; sort by width.
- [ ] De-emphasis 0x3100 = 1 for less hiss on broadcast stations.
- [ ] Automatic attenuation (RESONIK, AM with AGC on): RSSI 65 dBuV or more three times in a
  row: +6 up to 36; below 40 twice: -6.

**FM**
- [ ] 50 us de-emphasis for Europe: 0x1100 = 1.
- [ ] Optional: filter 0x1102 (0 auto, 1 = 110, 2 = 84, 3 = 60, 4 = 40 kHz), force mono
  (0x1800 = 0x1801 = 127), soft mute 0x1302 = 0, lower limit 64 MHz.

## 6. Display and operation

- [ ] Live S-meter every 500 ms. The code exists but is commented out in the main loop.
  **Risk:** a v0.41 user reported "a fairly loud click" from the S-meter update and asked to
  disable it, which may be why it is commented out. Make it optional, or read less often, or
  only after tuning. The same applies to squelch and automatic attenuation. Check the reading with a large BFO offset [try].
  Before blaming the S-meter, check the keypad scan (section 7): it already puts START/STOP
  edges on the SI4732's I2C lines about 100 times per second.
- [ ] 9 kHz step for European medium and long wave.
- [ ] Seek in AM/FM (hold STAR): properties 0x3400-0x3404 or 0x1400-0x1404, then poll; any key
  cancels. Compiled, not simulated. The chip can't seek in SSB. RESONIK does that in software:
  1 kHz steps, stop 4 dB above the lowest RSSI seen, give up after 200 kHz.
- [ ] Battery percentage. The HF screen has no low-battery warning at all today.
- [ ] Crystal calibration **scaled with the frequency** (20 B): one ppm value, applied as
  BFO correction -ppm x f in SSB and CW. The UV-K5 reports in the KD8CEC issues grow with
  frequency, about 100 ppm everywhere:

  | Issue | Frequency | Reported error | Error |
  |---|---:|---:|---:|
  | 83 | 5 MHz | about 500 Hz | about 100 ppm |
  | 83 | 10 MHz | about 1 kHz | about 100 ppm |
  | 77 | 14 MHz | 1.49 kHz | about 106 ppm |
  | 80 | 14 MHz | about 1.4 kHz | about 100 ppm |

  The ppm column is calculated from the reported values. Such an error comes from the
  32.768 kHz crystal and its load capacitors, so one value per radio fixes all bands. A
  per-band trim is a possible later addition: F4HXN measured about +70 Hz on 40 m and -57 to
  -70 Hz on 20 m on one ATS Mini, which no single ppm value fixes, but that residual is
  about 20 times smaller than the UV-K5 error. Confirm on our radio with a few time signals.
  The value fits into `SI4735_ROM2` (its unused `xtalAdjVal` field).
- [ ] Remember the mode when leaving the HF screen [code]. Every entry runs
  `SetSI4735Mode(MODE_FM)` then `SetSI4735Mode(MODE_AM)`, and `SI4735_ROM1` has no mode
  field, so USB/LSB/CW is lost. A spare byte in `SI4735_ROM2` is enough.
- [ ] Mode per entry in the band list (issue 83: 5.505 MHz USB is recalled as AM, because
  the mode comes from `swband[].currentMode`). Lower priority than the default mode per
  band below, since only one frequency per band is stored.
- [ ] Jump through normal memory channels below 30 MHz (needs no new EEPROM). Compiled only.
  Check first that channels below 18 MHz can be stored at all.
- [ ] Squelch on SNR for AM/FM. Doesn't work in SSB, where the SNR reads 0.
- [ ] Save the digits below 1 kHz in `SI4735_ROM2`.
- [ ] Default mode and step per band; mode change with the side-key band change.
- [ ] Nice to have: A/B frequency, key lock, mute key, time-signal/beacon presets, RDS name,
  RSSI scan or waterfall (interrupts the sound).

## 7. Stage 2 and experiments (need a radio)

- [ ] **V1 SSB patch** from the ats-mini community (discussion 377): fewer tuning artifacts.
  1,096 B more. Its author told KD8CEC "Sure you can use them however you want. They are very
  experimental though". Compare with the stock patch by ear before spending the flash.
- [ ] V1 AM patch, only in a listening-only build (no CW transmit, scan ranges, audio bar or
  F-cal: 58,736 B, 2,704 B free [size]). Don't read the frequency back right after tuning
  (ats-mini issue 391).
- [ ] **Larger EEPROM** (M24M02, 256 KB, or a 64 KB type): moves the SSB patch out of flash and
  frees about 7.7 KB. A working example for this radio is the
  [Mobilink fork](https://github.com/dikei100/UV-K5-Mobilink-SI4732-2MB-EEPROM): patch at the
  end of the EEPROM with a signature check, page writes, detection of the chip at boot.
  Would also make room for the V1 patches and for more memories. Needs a chip swap.
- [ ] Hardware: a reader reports much better reception around 600 kHz with a 1 mH choke at the
  antenna input.
- [ ] Watch for newer patches: V2/V3 are too big or buggy. On 9 October 2026 the author gave up
  V2's Weaver demodulator; the next version will build on the normal SSB patch.
- [ ] Antenna capacitor on automatic below 1.8 MHz. Others report it helps loops but can lose
  signal on a whip, and it needs 70-80 ms to settle. Make it switchable or drop it.
- [ ] Put the BK4819 to sleep while the HF screen is open: less current, maybe less noise.
  Not with `HF_DualWatch`. Check that reception returns on exit.
- [ ] Noise from the backlight PWM (1 kHz): compare brightness levels on a weak signal.
- [ ] Clicks from the keypad scan [try]. Keypad columns 4 and 5 are PA10/PA11, the I2C
  clock and data lines (`driver/gpio.h`). The HF loop calls `KEYBOARD_Poll()` about every
  10 ms, and each call drives these lines and ends with `I2C_Stop()`, so the SI4732 sees
  bus activity about 100 times per second. Users blame the S-meter for ticking (issues 58,
  59), but its periodic read is commented out. Test: scan every 50 ms in the HF loop, or
  scan only row 0 (side keys, no PA10/PA11 edges) between full scans, and listen on a weak
  signal.
- [ ] SI4732 volume is fixed at 63 in the HF screen (`SI4735_setVolume(63)`); only
  `HF_DualVol` is adjustable. Issue 80 reports distorted FM broadcast audio. Try a lower
  fixed value or a setting [try].
- [ ] Coarse crystal correction with 0x0201 (about 30 ppm per step). A hamskey.com reader
  fixed a 3 kHz error with 10 pF crystal capacitors.

## 8. Rejected

- Noise blanker (0x3900-0x3904): not available in the SI4732.
- NBFM patch: only 64-108 MHz; the BK4819 already does FM from 18 MHz.
- Airband through harmonics (Ophis): the BK4819 covers it.
- Equalizer: the chip has none. Patches V2 (12.9 KB) and V3 AM: too big.
- FT8, RTTY, SSTV decoders: no flash, SSTV not wanted. Whether the MCU can sample the SI4732
  audio was not checked.
- Compressing the patch: it is encrypted, so only the framing can be saved.
- Writing our own chip firmware: the DSP instruction set isn't public. The patch author won't
  publish sources because the format is Silicon Labs' own. Raw I/Q output has only been
  discussed, not shown.
- Faster I2C: ats-mini issue 249 suspects it of distorting SSB.

## 9. Suggested order

1. Decide about AM fix (section 2), then make a new branch.
2. Commit 1: bug fixes. Commit 2: compact patch and loader. Commit 3: tuning.
   Commit 4: `ApplyAudio()`, AM filters. Then a radio test before going on.
3. Live meter, 9 kHz step, CW pitch, FM de-emphasis, sync AM, battery, seek.
4. V1 patch and the experiments.

Prototype in `doc/hf-prototype/`. The scripts use the WSL folder `~/hf-si4732-proto`; if that
is gone, start from a copy of `hf-si4732` named `new` in it.

- `proto.py TREE` turns a copy into stage 1; `ideas.py TREE IDEA...` adds single ideas.
- `sizes2.sh`, `sizes3.sh`, `packs.sh` measure flash; `trace*.sh`, `scen.sh`, `bugs.sh`,
  `idea_trace.sh` run key presses on the simulated chip; `math.*` checks the tuning.
- Showed the intended behavior in the simulation: fixes, first digit, sync AM, antenna
  capacitor, CW pitch, AGC slow. CWR sends the right sideband, but the pitch offset was not
  exercised (simulated tone 0). Seek: only the five properties were seen, the simulated chip
  has no seek. The rest are compile-and-measure sketches.
- `trace.sh new` makes the copy `new` from this repository; `prep.sh` turns it into `proto`.
- `mkpatch.py` rebuilds `patch_tight.h` and needs `patchtool.py` plus the ats-mini `patches`
  folder. `rows_*.bin` are the original patch rows that `rows.sh` compares with.
- `patch_tight.h` and `rows_v1*.bin` contain the V1 patches. Their author allowed any use, but
  the underlying format and code belong to Silicon Labs. Decide before publishing them.
- `w.ps1` runs a command in this folder inside WSL.

## 10. Radio checklist

- [ ] Hold UP in SSB through several 24 kHz borders: no gaps, no clicks, right pitch.
- [ ] A known carrier (time signal) reads the same in USB, LSB and CW, near and far from a
  grid point.
- [ ] Loudness AM against SSB; strong station at night with AGC on and with each ATT step.
- [ ] Each AM and SSB filter is audibly different.
- [ ] Sync AM on a fading station against AM and USB.
- [ ] FM: side keys, band list, EXIT; then the short-wave band memories are unchanged.
- [ ] Leaving HF: normal reception, CW transmit and sidetone work; dual watch too.

## 11. Sources

- [SSB/NBFM patch guide](https://f4ayk.fr/SI473X/Images/si4735_SSB_NBFM_programming_guide.pdf),
  [AN332](https://www.skyworksinc.com/-/media/skyworks/sL/documents/public/application-notes/aN332.pdf)
- [ats-mini](https://github.com/esp32-si4732/ats-mini): issues 13, 46, 97, 249, 391;
  discussions 73, 377 (patches), 409
- [Synchronous AM branch](https://github.com/armegia/ats-mini/tree/pr/synchronous-am),
  [ATS_EX](https://github.com/goshante/ats20_ats_ex)
- [RESONIK](https://github.com/ep3mhb/resonik-ats-mini): auto attenuation, SSB seek, CW pitch
- [NOVA](https://github.com/isod89/nova-firmware),
  [UnleashedATS](https://github.com/Danucosukosuko/UnleashedATS),
  [Ophis](https://github.com/Ophis-Works/ophis-ats-20),
  [ats25-scan](https://github.com/Luke1970/ats25-scan)
- For this radio family: [uvk6-reborn](https://github.com/lsongdev/uvk6-reborn),
  [F4HWN HF app](https://github.com/Xserv-dev/HF-SI4732-app-for-F4HWN-forked-from-FM-app),
  [RT-880](https://github.com/YaziAranea/RT880-UV98-Rust-Firmware)
- [EEVblog thread by the patch author](https://www.eevblog.com/forum/rf-microwave/si473x-radios-improvement-topic/),
  [F4HXN calibration measurements](https://github.com/F4HXN/ats-mini-wspr),
  [awesome-ats-mini project list](https://github.com/esp32-si4732/awesome-ats-mini)
- For this radio, not read in detail: [miramir](https://github.com/miramir/uv-k5-firmware)
  (F4HWN with SI4732)
- [pu2clr library, issue 15](https://github.com/pu2clr/SI4735/issues/15) (AGC noise)
- KD8CEC: [HF introduction](http://www.hamskey.com/2024/02/introduction-to-uv-k5-hf-fullband.html),
  [SSB reception](http://www.hamskey.com/2024/02/uv-k5s-hf-full-band-reception-lsb-usb.html)

- [CEC HF v0.41 page](http://www.hamskey.com/2024/03/introduction-to-uv-k5-hf-fullband.html)
  and its comments (user reports quoted above)

Not covered: no sign of SI4732 support in IJV was found. KD8CEC's RT-950 Pro firmware uses the
SI4732 too but is in closed beta (December 2026). Its
[announcements](https://www.hamskey.com/2026/11/radtel-rt-950-pro-custom-firmware_01077002711.html)
and [Ferrite](https://hamradio.my/ferrite-firmware-radtel-rt-950-pro/) are worth a look later.
