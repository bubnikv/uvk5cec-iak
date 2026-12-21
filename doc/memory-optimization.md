# Memory optimization: hf-si4732 (CEC_0.51HF)

Findings from measuring and reducing flash, RAM and EEPROM use of the SI4732 HF
firmware in `hf-si4732/`. Measured 2026-12-18.

All sizes come from **GCC 13.3** (xPack `arm-none-eabi-gcc 13.3.1`) in WSL unless
stated; other versions give different sizes. Nothing here has been tested on a
radio yet.

## Recommended compiler

**Use xPack `arm-none-eabi-gcc` 13.3.1-1.1**
(<https://github.com/xpack-dev-tools/arm-none-eabi-gcc-xpack/releases/tag/v13.3.1-1.1>).
It gives the smallest image for the current Makefile defaults, and the compiler
flags were tuned with it. The defaults, built with each version (limit 61,440 B):

| xPack GCC | Image | Free |
|---|---|---|
| **13.3.1-1.1 (recommended)** | **61,092 B** | **348 B** |
| 14.2.1-1.1 | 61,144 B | 296 B |
| 10.3.1-2.3 | 61,200 B | 240 B |
| 12.3.1-1.2 | 62,128 B | **688 B over: does not link** |

- 10.3, 13.3 and 14.2 are within 108 B of each other, and the order can change with
  the enabled features. RAM is 2,800 B with all four.
- Do not use GCC 12 with the defaults.
- Only these xPack packages were measured. Other packages of the same GCC version
  (Arm's "10 2021.10", Linux distributions) may ship a different C library and give
  slightly different sizes.
- `hf-si4732/Dockerfile` installs whatever GCC Arch Linux currently ships, so its
  image size is not predictable and was not measured.

## Summary

Limits: flash 60 KB (61,440 B; the bootloader takes the rest), RAM 16 KB, EEPROM 8 KB.

| Build | Flash | RAM (data + bss) |
|---|---|---|
| Original tree | 61,460 B (**20 B over the limit**) | 3,088 B |
| Band table made `const` | 61,384 B | 2,768 B |
| + compact integer division | 60,744 B | 2,768 B |
| + small `sprintf` | 59,960 B | 2,768 B |
| + `-fno-reorder-blocks` | 59,772 B (1,668 B free) | 2,768 B |
| + VOX and flashlight turned off | 58,676 B (2,764 B free) | 2,752 B |
| + compiler flags from a flag search | 57,556 B (3,884 B free) | 2,752 B |
| + table-driven settings load/save | 57,340 B (4,100 B free) | 2,752 B |
| + table-driven menu get/set | 57,084 B (4,356 B free) | 2,760 B (alignment padding only) |
| + shared pin helper in the I2C driver | 56,892 B (4,548 B free) | 2,760 B |
| + menu values from a table, `voice_id` dropped | 56,796 B (4,644 B free) | 2,760 B |
| + programming lock (AES) made optional, off | **56,484 B (4,956 B free)** | **2,716 B** |

**Makefile defaults since change 11:** the build now ships with CW transmit
complete (keyed-character display and quick-send panel included, both key types,
the `CW AD1`–`AD4` menu) plus scan ranges, the audio bar and the
frequency-calibration menu: **61,092 B (348 B free)**, 2,800 B RAM, no warnings.
The sizes in the table above, and in the sections below unless stated, are
without these features (`ENABLE_CEC_CWTX=0`, the three extras off).

RAM was never under pressure (about 3 KB of 16 KB). Flash is the constraint.

## Where the flash goes

Largest items in the LTO build after change 6 (57,556 B, without CW transmit):

| Item | Bytes | Notes |
|---|---|---|
| `ssb_patch_content` (SSB patch for the SI4732) | 7,735 | + 110 B `cmd_0x15` table; see below |
| Menu code (`UI_DisplayMenu`, `MENU_*`, `MenuList`, option strings) | 7,253 | |
| `Main` (LTO inlines most of the init and main loop into it) | 6,584 | |
| SI4732 driver and HF radio screen, without the patch | 3,564 | |
| `processFKeyFunction` | 2,938 | includes the inlined HF radio screen loop |
| Settings load/save (`SETTINGS_*`) | 2,682 | |
| Fonts (`gFontBig` 1,316, `gFontSmall` 564, `gFont3x5` 288, `gFontBigDigits` 220) | 2,388 | |
| Scanner (CTCSS/DCS/frequency scanner plus channel-scan start/stop) | 1,856 | |
| All string literals | ≈1,200 | little duplication |
| `sprintf_` | 722 | was 1,576 B, see change 3 |
| Library code from newlib and libgcc | ≈200 | `memcpy`, `memset`, `memmove`, `memcmp`, `strlen`, `strcpy`, switch helpers |

### The SSB patch

- It is a `static const` array in `driver/patch_ssb_compressed.h`, compiled into
  **flash**, not EEPROM. `cec_radio.c` sends it to the SI4732's RAM over I2C with
  `SI4735_loadCompressedPatch()` each time the radio enters LSB/USB/CW.
- It is the `amrx_6_0_1_ssbrx_patch_init_0xA902` patch: 1,105 lines of 8 bytes.
  The constant first byte of each line (0x15 or 0x16) is already stripped, so 7 bytes
  per line are stored.
- **It cannot be compressed.** The data is effectively random: order-0 entropy is
  7.88 bits/byte, zlib gets 7,735 → 7,599 B and LZMA 7,645 B.
- `patch_full.h` and `patch_init.h` are not compiled. `downloadPatchFromEeprom()`
  exists in `driver/cec_si4735.c` but nothing calls it.

### EEPROM

- The stock EEPROM is 8 KB and fully allocated: channels, settings, and the CEC
  data up to `0x1FFF`. `EEPROM_WriteBuffer()` refuses addresses at or above `0x2000`.
- There is nothing to cut in EEPROM without dropping stored data (channels, CW
  memories and so on).
- The patch cannot be moved into the stock EEPROM: it doesn't fit.

## Changes made

The PC checks described below can be rerun with `hf-si4732/tests/run_all.sh`; see
`hf-si4732/tests/README.md`.

### 1. Band table `swband` made `const` (`cec_radio.c`)

The 20-band table was a 320-byte array in RAM that nothing writes to. It is now
`const`, so it stays in flash. The fields were reordered to avoid padding, and the
unused `currentStep` and `adjBFO` fields were removed. Each entry went from 16 B to
10 B.

**Saved:** 320 B RAM and 76 B flash.

### 2. Compact integer division (`helper/aeabi_div.c`)

The Cortex-M0 has no divide instruction, so every `/` and `%` calls a libgcc helper.
libgcc's helpers are unrolled for speed and take about 730 B. They are replaced with
a shift-and-subtract version of 110 B, which provides `__aeabi_uidiv`,
`__aeabi_uidivmod`, `__aeabi_idiv`, `__aeabi_idivmod`, `__udivsi3` and `__divsi3`.

- Divide by zero behaves like libgcc: quotient 0, remainder = dividend.
- The functions are marked `used`. Without that, LTO drops them, because calls to
  these helpers are only created after LTO has decided what is referenced.
- Each division is slower (up to 32 loop iterations). That doesn't matter for the
  UI and settings arithmetic that uses it.
- **Verified:** 78.7 million PC test cases against native `/` and `%`, including
  edge cases, with 0 failures. All 73 call sites in the firmware link to the new
  routines, and nothing is linked from libgcc.

**Saved:** 640 B flash.

### 3. Small `sprintf` (`helper/tiny_printf.c`, Makefile `ENABLE_TINY_PRINTF ?= 1`)

The firmware only formats `%d %u %s %c %o %%`, with width, the `-` and `0` flags,
and `%.Ns`; nothing uses the return value. The replacement `sprintf_` is 796 B,
against 1,576 B for the library.

- **Supports:** the flags `- 0 + space`; width and precision, including `*`; the
  length modifiers `h hh l z j t`; and the conversions `d i u o x X c s %`.
- **Not supported:** floats, `ll`, `%p`, `%b`, and the `#` prefix (accepted and
  ignored).
- Set `ENABLE_TINY_PRINTF=0` to go back to `external/printf`.
- **Verified:** 29,400 PC cases compared byte for byte (text, terminating NUL and
  return value) with the original library built with the firmware's
  `printf_config.h`, with 0 differences. They cover all 90 format strings in the
  built sources, each with 60 random argument sets, plus random formats.

**Saved:** 784 B flash.

### 4. `-fno-reorder-blocks` (Makefile, GCC branch)

This stops GCC rearranging code blocks for speed. It changes only code layout, not
behaviour.

**Saved:** 188 B flash.

### 5. VOX and flashlight turned off (Makefile)

`ENABLE_VOX ?= 0` and `ENABLE_FLASHLIGHT ?= 0`.

- The flashlight LED is gone on the target hardware: its place is taken by an HF
  connector. With the switch off, `app/flashlight.c` is not compiled, and nothing
  else drives the LED pin (`GPIOC_PIN_FLASHLIGHT`, PC3).
- VOX is lost.

**Saved:** 1,096 B flash and 16 B RAM.

### 6. Compiler flags from a flag search (Makefile, GCC branch)

75 GCC optimizer flags and parameters were each tried on their own against the
58,676 B build. The 17 that helped were then combined by greedy search: each round
added the flag that saved the most on top of the ones already chosen, until none
helped. Adopted, with the saving of each step:

| Flag | Step |
|---|---|
| `-fno-tree-dominator-opts` | −364 B |
| `-fno-ipa-sra` | −268 B |
| `-fno-tree-forwprop` | −132 B |
| `-fno-move-loop-invariants` | −108 B |
| `-fno-tree-loop-im` | −104 B |
| `-fno-builtin` removed | −84 B |
| `-fno-partial-inlining` | −32 B |
| `-fno-strict-aliasing` | −16 B |
| `-fno-schedule-insns2` | −12 B |

- All but one only turn optimizations off, which does not change what the program
  does. `-fno-strict-aliasing` also makes code that reinterprets one type as
  another safe.
- `-fno-builtin` was dropped so that GCC may treat `memset`, `strlen` and the like
  as known functions. No source file defines its own version of any of them, so
  this is safe.
- Some loops run slightly slower. Nothing in the firmware depends on that: timing
  comes from SysTick delays.
- The flags are passed at compile time only. LTO carries them into the link: the
  real build gives the same size as the measurement builds, which passed them at
  both steps.
- The search was done with GCC 13.3 only. Another GCC version would need its own
  search.

**Saved:** 1,120 B flash. Both the default build (57,556 B) and the CW build
(60,660 B) link at the real 60 KB limit with no warnings.

### 7. Table-driven settings load/save (`settings.c`)

33 settings (38 with VOX, NOAA and DTMF calling built in) are one byte in EEPROM
and one byte in `gEeprom`, loaded as
"value < limit ? value : default" and saved unchanged. They are now described by
one table, `gSettingsBytes` (EEPROM address, field offset, limit, default; 4 B per
entry), and applied by `SETTINGS_TableBlock()` to each 8-byte block that
`SETTINGS_InitEEPROM()` reads or `SETTINGS_SaveSettings()` writes.

- EEPROM reads and writes happen in the same order, at the same addresses and
  with the same contents as before, including the quirk that bytes 1–4 of block
  `0x0ED0` repeat the `0x0EA8` values when DTMF calling is not built in.
- Settings with packed bits, ×10 scaling, a lower bound (`FreqChannel`), or that
  live outside `gEeprom` (`gSetting_*`, CW, HF) are still handled in code.
- A compile-time check rejects table entries that are not one byte or sit beyond
  offset 255.
- **Verified on the PC:** the old and new `settings.c` were each built into a
  harness with a simulated 8 KB EEPROM. 480,000 cases, all identical, across 8
  build configurations (default; CW; CW without keypad keys; CW without the
  mic-jack key; VOX; NOAA; DTMF calling; all of these together). Three tests per
  case:
  - load from a random EEPROM image, then compare every settings variable;
  - load, save, then compare the whole EEPROM image;
  - random values in every settings variable, save, then compare the image.
  Two deliberately planted bugs (a limit off by one, a missing save) were both
  detected.

**Saved:** 216 B flash. The load and save code went from 1,824 B to 1,400 B; the
table and helper take 208 B. It is less than estimated because about half of the
checks need code (see above).

### 8. Table-driven menu get/set (`app/menu.c`)

37 menu items in the default build only show and store one byte: a `gEeprom` field, a
`gSetting_*`/CW/HF variable, or a field of the current VFO. They are now listed in
three tables (`gMenuByteIds`, `gMenuBytePtrs`, `gMenuVfoOffsets`, 161 B together):

- `MENU_ShowCurrentSetting` looks the item up first and returns its byte.
- `MENU_AcceptSetting` looks it up, stores the byte, then runs the switch, which
  now holds only the extra work some items need (reconfigure the VFO, reload the
  mic calibration, set the SI4732 volume, …). Items without extra work need no
  case: a variable item asks for the settings to be saved, a VFO item asks for
  the channel to be saved, as before.
- A compile-time check rejects entries that are not one byte, and one that the
  three tables have the same length.
- The menu ID is passed to the lookup as a byte. `UI_MENU_GetCurrentMenuId()`
  returns an `int`, but it only ever returns a `uint8_t` menu ID.

**Verified on the PC:** the old and new `app/menu.c` were each compiled on the PC
and linked against generated stubs: every function they call logs its name and
returns a fixed value, and every variable they use is filled with random bytes.
Each case picks a random menu ID (all 256), a random selection (including values
outside the limits) and calls `MENU_ShowCurrentSetting` or `MENU_AcceptSetting`.
It then compares a hash of every variable, the VFO and the list of calls made.
4,000,000 cases, all identical, in 4 build configurations: default; CW; SSTV; and
everything with a menu item (CW, VOX, NOAA, DTMF calling and receive, alarm,
scrambler, BCL, voice, key lock, live seek, F-lock unlock counter, audio bar,
frequency calibration, rig info). Two deliberately planted bugs (two table entries
swapped, a wrong save request) were both detected.

**Saved:** 256 B flash in the default build, more with the optional features
(CW 516 B, SSTV 484 B), because those add more items to the tables.
`MENU_AcceptSetting` went from 1,376 B to 1,068 B and `MENU_ShowCurrentSetting`
from 852 B to 508 B.

### 9. Shared pin helper in the bit-banged I2C driver (`driver/i2c.c`)

The I2C bus to the EEPROM and the SI4732 is driven by toggling GPIO pins. Each pin
change was an inlined read-modify-write of `GPIOA->DATA` followed by a
`SYSTICK_DelayUs(1)` call: 22 places in the source. They now go through one helper,
`I2C_SetPin(pin, level)`, which does the same write and the same delay; switching
SDA between input and output also moved into two helpers. The public functions
and the order of every register access are unchanged.

- Each pin change now costs a function call more, a few CPU cycles next to the
  1 µs delay that follows it, so the bus gets very slightly slower.
- **Verified on the PC:** the old and new `i2c.c` were compiled against
  replacement headers that log every access to `GPIOA->DATA`, `GPIOA->DIR` and
  the two PORTCON registers, every delay, and the register values at each delay.
  The "device" sets a random SDA level at each delay. 900,000 calls of all six
  public functions with random data, about 1.5 billion logged events: identical.
  Two planted bugs (two register writes swapped, an extra delay) were both
  detected.

**Saved:** 192 B flash in every build measured. `I2C_Write` went from 244 B to
128 B and `I2C_Read` from 236 B to 112 B; the helpers take 134 B.

Sending each SI4732 command as one byte array instead of one `Wire_Write` call
per byte was looked at too and not done: only 50 `Wire_Write` calls in 14
commands survive in the build (LTO drops the rest of the driver), and most bytes
are computed, so it would save roughly 100 B.

### 10. Menu values shown from a table; `voice_id` dropped (`ui/menu.c`, `ui/menu.h`)

Each `MenuList` entry stored a voice prompt ID, which nothing reads without
`ENABLE_VOICE` (off in this build). That byte now holds the index of the list of
strings the item's value is shown from (`MENU_VALUES_OFF_ON`, `…_TXP`, …, or 0).
`UI_DisplayMenu` looks the list up once (`gMenuValueStrings`, `gMenuValueStride`,
21 lists, 105 B) and copies the string, instead of 25 switch cases each doing its
own `strcpy`. The cases left in the switch only add to it: the backlight level for
`BackLt`, the scrambler for `Scramb`, the "READ MANUAL" text for `F Lock`.

- The voice ID stays in the source (`MENU_ITEM(...)`) and is stored again when
  `ENABLE_VOICE` is on.
- `MenuList` keeps its size (9 B per item): the saving is in `UI_DisplayMenu`,
  which went from 2,074 B to 1,878 B.
- **Verified on the PC:** the old and new `ui/menu.c` were each built with the
  current `app/menu.c` (for the real menu limits) and the firmware's own
  `sprintf`, against generated stubs as for change 8. Each case picks a random
  menu item and a random value within its limits, random sub-menu, edit and
  confirmation states, and random contents for every variable the menu code
  reads. It logs every string printed (text and position) and every function
  called, and hashes every variable, including the frame buffer. 800,000 cases
  in 4 configurations (default; CW; SSTV; everything with a menu item):
  identical. Two planted bugs (the wrong list on one item each) were detected.

**Saved:** 96 B in the default build, 92–108 B in the other builds measured,
except scan ranges + audio bar + frequency-calibration menu, which grew by 48 B:
there the menu code shrank as well, but LTO inlined differently in unrelated
functions (`HandleReceive` +92 B, `FUNCTION_Select` +44 B).

### 11. Programming lock made optional, off by default (Makefile `ENABLE_UART_AES_LOCK ?= 0`)

The stock firmware can lock the radio against the programming cable: if a custom
AES key is stored at EEPROM `0x0F30`, PC reads and writes are refused until the
PC answers a challenge encrypted with that key (`app/uart.c`, the DP32G030's AES
block in `driver/aes.c`). CHIRP does not use this. With the switch off:

- the key is not loaded, `driver/aes.o` is not built, and the lock variables
  (`gCustomAesKey`, `bHasCustomAesKey`, `gChallenge`, `gTryCount`, `gIsLocked`,
  `gDefaultAesKey`) are gone;
- the radio always reports "no custom key" and "not locked", and EEPROM reads and
  writes over the cable are always allowed (as they already were without a key);
- the challenge sent to the PC stays all zeros, as before: nothing ever set it.

It also fixes a bug: with a custom key stored, `SETTINGS_InitEEPROM` returned
before loading the KD8CEC settings (CW tone, HF dual watch and volume, live seek,
the CW settings), so they were never loaded. Without the lock that return is gone.
With `ENABLE_UART_AES_LOCK=1` the behaviour, bug included, is unchanged. The main
firmware's `settings.c` (repo root) has the same early return and is not changed.

**Verified:**
- With `ENABLE_UART_AES_LOCK=1` the firmware is byte-identical to the build
  before this change (default and CW builds compared).
- With it off, the settings harness from change 7 (old against new `settings.c`,
  20,000 cases per mode, default and CW): identical whenever no key is stored. With
  a key stored, only the KD8CEC variables differ, because they now load (and are
  therefore saved with their real values).

**Saved:** 312 B flash and 44 B RAM in the default build (CW 336 B, SSTV 212 B).

## Measured but not worth doing

**`AUDIO_PlayBeep` as a table** (tested after change 11, then reverted): a 20 B
table of frequency, length, repeat count and "plays with key beeps off" for the
10 beeps, replacing two switches. The function went from 404 B to 352 B, but the
new read-only data shifted the layout and LTO's choices elsewhere: −52 B default,
+36 B SSTV, +168 B CW. A separate section for the table did not help; replacing
only the five-way "always plays" check with a bit mask gave +4 B default, +92 B
CW. Not worth it.

Flags from the search that were not adopted either saved less than 30 B or made
the firmware bigger. Changes are against the 58,676 B build (some from an earlier
run, against 60,744 B).

| Flag | Change |
|---|---|
| `-Oz` | identical to `-Os` |
| `--param=max-inline-insns-auto=0`, `-fira-loop-pressure`, `-fno-tree-copy-prop`, `-fno-tree-tail-merge` | −24 to −4 B alone, nothing on top of change 6 |
| `-fdelete-null-pointer-checks` | −8 B; not used, because the original Makefile turns it off on purpose |
| `-mcpu=cortex-m0.small-multiply` | +92 B |
| `-fipa-pta` | +100 B |
| `-fno-inline-functions-called-once` | +120 B |
| `-flto-partition=one` | +316 B |
| `-fno-jump-tables` | +448 B |
| `-fno-short-enums` | +764 B flash, +132 B RAM |
| `-fno-gcse` | +868 B |
| `-fno-ipa-cp` | +920 B |
| `-fno-section-anchors` | +1,584 B |
| `-fno-crossjumping` | +1,616 B |
| No LTO | +4,900 B |
| `-fno-toplevel-reorder` | +21 KB |

**`-fipa-pta` is not adopted.** It is only effective on the LTO link command line.
There it saves 160 B in the default build, but only 44 B with CW transmit, and adds
140 B to CW with everything on and keypad keying only. It is also the one flag that
turns extra analysis on rather than off, and it is not part of any `-O` level.

### GCC versions

For the current defaults see "Recommended compiler" at the top. This older
comparison was made after change 6, without CW transmit and the three extras: the
same tree built with four xPack GCC versions. "Own flags" is a separate greedy
search for each version over the same 22 candidate flags, starting from the
build without change 6.

| GCC | Original tree | Without change 6 | With change 6 | Own flags |
|---|---|---|---|---|
| 10.3.1 (the README's version) | 61,280 B | 58,464 B | 57,584 B | 57,392 B |
| 12.3.1 | 62,396 B | 59,636 B | 58,560 B | not searched |
| 13.3.1 (used here) | 61,460 B | 58,676 B | **57,556 B** | 57,396 B |
| 14.2.1 | 61,264 B | 58,532 B | 57,552 B | 57,344 B |

- The original tree does fit with GCC 10.3, as the README says (160 B free); with
  GCC 13 it is 20 B over.
- With the flags of change 6, GCC 10, 13 and 14 are within 32 B of each other. The
  "own flags" results all include `-fipa-pta` (see above), so 160–210 B of their
  lead depends on it.
- GCC 12 makes the biggest code here, by about 1 KB.
- Moving away from GCC 13.3 is not worth it. The Makefile works with all four, but
  the current defaults do not fit with GCC 12.

**Unused feature modules cost nothing.** `cecgps`, `cecaprs`, `ceccat`, `cecrtty` and
`minmea` are always compiled, but nothing outside them calls in, so LTO drops them.
`minmea` makes the linker pull `strtol` and the ctype table out of the C library,
but both are discarded again and are not in the binary.

**Nothing to gain from strings, padding or library code.** String literals total
about 1.2 KB with little duplication, alignment padding about 300 B, and the C
library and libgcc code that remains about 200 B.

## Further options (need a decision)

### Feature switches

Each switch was turned off on its own. The first three rows are measured against
the 57,084 B build (after change 8), the others against the 57,556 B build. VOX
and flashlight are already off (see change 5). With the current defaults (61,092 B),
`ENABLE_AM_FIX=0` saves 664 B and `ENABLE_RSSI_BAR=0` 256 B.

| Switch off | Flash saved | Effect |
|---|---|---|
| `ENABLE_UART` | 1,544 B (+548 B RAM) | No programming from the PC (CHIRP); also needed by the digital modes. With CW transmit it only links if `ENABLE_CEC_CW_EXTKEY=0` too: the mic-jack key code calls `UART_Init`. Keypad keying only: 60,448 B with UART, 59,108 B without |
| `ENABLE_AM_FIX` | 488 B | Worse VHF AM (airband) reception on the BK4819 |
| `ENABLE_RSSI_BAR` | 224 B | Signal bar lost on the BK4819 (VHF/UHF) main screen only; the HF screen draws its own |
| `ENABLE_COPY_CHAN_TO_VFO` | 136 B | Feature lost |
| `ENABLE_BIG_FREQ` | 124 B | Big frequency digits lost |
| `ENABLE_WIDE_RX` | 60 B | Feature lost |
| Others | ≈0 | DTMF calling and receive, scrambler and the rest are already off |

### Code changes

Ordered by size. Sizes marked "estimate" come from the size of the code involved,
not from a build.

| Option | Flash saved | Cost / risk |
|---|---|---|
| Move the SSB patch to a 64 KB EEPROM | ≈7.7 KB | Replace the 8 KB chip with a 24C512-class part (same I2C address, two-byte addressing). Raise the `0x2000` write limit, write the patch once over UART (the protocol already uses 16-bit offsets), and add a small loader that reads it from EEPROM, with a fallback (no SSB) when it is missing. This is the only large single saving left. |
| Rewrite more of the menu code to be table-driven | ~0.1–0.2 KB (estimate) | Changes 8 and 10 took the repetitive parts. What is left in `UI_DisplayMenu` (1,878 B) and `MENU_ProcessKeys` (1,252 B) is mostly special cases. |
| A switch to leave out the CTCSS/DCS/frequency scanner (F+4, used to copy another radio's frequency and tone) | ≈1.5 KB (its own functions are 1,520 B) | Feature lost; mostly useful on VHF/UHF. Normal channel and frequency scanning stays. Medium work: the scanner hooks into the key handling, the screen table and the main loop. |
| SI4732 driver: send each command from a byte array instead of one `Wire_Write` call per byte | ~100 B (estimate; only 50 calls in 14 commands survive LTO, see change 9) | Medium. Every SI4732 mode (FM, AM, SSB, CW, patch loading) needs testing on the radio. |
| A switch to leave out DTMF transmit (PTT ID, sending DTMF codes) | ≈0.35 KB | Feature lost |
| Show lowercase as uppercase in the big font | 364 B | Visible change. The big font draws channel names, which can contain any character, so unused glyphs cannot simply be dropped. |
| Table-driven register writes (`BK4819_Init`, `BOARD_PORTCON_Init`, …) | ~100–300 B (estimate) | Low gain: the 119 `BK4819_WriteRegister` calls are spread over 25 functions, so few runs are long enough to benefit |

## Comparison with the main firmware (repo root, CEC_0.3V)

Built with the same toolchain and settings.

| | Root (CEC_0.3V) | HF build without CW and the extras | HF build, Makefile defaults |
|---|---|---|---|
| Flash (limit 61,440 B) | 61,256 B (184 B free) | 56,484 B (4,956 B free) | 61,092 B (348 B free) |
| RAM (data + bss) | 2,692 B | 2,716 B | 2,800 B |
| EEPROM | the full 8 KB map | the same 8 KB map | the same 8 KB map |

- **EEPROM:** both trees use the same layout. The root's extra settings (spectrum,
  SSTV configuration, CW memories) sit in CEC areas the HF tree also reserves. The
  HF tree reuses the FM-channel area at `0x0F20` for its band frequencies.
  `CEC_EEPROM_RIGINFO` (`0x2680`) lies beyond 8 KB but is not used anywhere.
- **Root optimizations:** the root has none of the changes above. Applying changes
  1–4 and 6 there would probably free about 2.5 KB (not measured on the root).
- **Root feature switches do nothing:** `ENABLE_CEC_SSTV`, `_APRS`, `_CAT`, `_RTTY`,
  `_FT4_FT8` and `_CW_DECODE` in the root Makefile only add compiler defines that no
  source file checks. Turning them off changes nothing; the features are always
  built in.
- **Not linked even in the root:** `ceccat`, `cecrtty`, `cecgps`, `cecswuart` and
  `cecwsprsend` (no callers), so there is nothing to port.

### Root features and their cost in the HF build

CW transmit, scan ranges, the audio bar and the frequency-calibration menu are now on
by default; the others are missing from the HF build.

Most of these transmit through the BK4819, so they work on VHF/UHF, not HF.
"Measured" means the HF build (57,556 B baseline) was rebuilt with the feature
switched on. Estimates are scaled from root builds without LTO.

| Feature | Notes | Cost in the HF build |
|---|---|---|
| CW transmit, keyer, memories, and display of keyed characters | Paddle or key on the mic jack (ADC channel 3), or PTT and MENU. The root's "CW decode" shows what you key; it does not decode received audio. | +3,104 B without the display and the panel, +4,172 B with everything (measured; see the CW section) |
| SSTV transmit | From the menu | +1,572 B (measured, `ENABLE_CEC_SSTV=1`) |
| Digital modes over the USB cable (FT8/FT4/WSPR) and remote control | The PC drives the radio, which transmits on VHF/UHF; needs UART | ~2.9 KB (estimate; `cecdigital.c` is not in the HF tree) |
| Spectrum with waterfall | F+5, BK4819 band | ~1.6 KB (estimate; `cecspectrum.c` is not in the HF tree) |
| APRS transmit (AX.25 AFSK1200: status, message, fixed position) | `ENABLE_CEC_APRS=1` changes nothing in the HF tree: the menu hook-up is missing | ~1.3 KB (estimate) |
| Scan ranges, audio bar, frequency-calibration menu | | +1,028 B together (measured) |
| CW "expert" mode, high-voltage check, SSTV/APRS sidetone | | ~156 B, ~60 B, ~8 B (root measurements) |
| FM radio on the BK1080 (`cecfmradio.c`) | Not applicable: the SI4732 mod removes the BK1080, and the HF build already does FM on the SI4732 | — |

### What fits in the HF build

Measured after change 11. First, from the build without CW and the extras (4,956 B
free). "Reduced CW" is CW transmit without the keyed-character display and with the
plain quick-send screen.

| Combination | Flash | Free |
|---|---|---|
| Scan ranges + audio bar + frequency-calibration menu | 57,236 B | 4,204 B |
| SSTV transmit | 57,916 B | 3,524 B |
| SSTV + scan ranges + audio bar + frequency-calibration menu | 58,736 B | 2,704 B |
| Reduced CW | 59,296 B | 2,144 B |
| CW transmit, everything, keypad keying only | 59,612 B | 1,828 B |
| Reduced CW + display | 60,048 B | 1,392 B |
| CW keying only (both key types, no memories) + SSTV | 60,220 B | 1,220 B |
| Reduced CW, keypad keying only + SSTV | 60,252 B | 1,188 B |
| CW transmit, everything (display + memory panel) | 60,336 B | 1,104 B |
| Reduced CW + SSTV | 60,868 B | 572 B |
| Reduced CW + display + SSTV | 61,620 B | **180 B over** |
| CW transmit, everything + SSTV | 61,904 B | **464 B over** |

With CW transmit complete, which is the default:

| CW everything, and … | Flash | Free |
|---|---|---|
| nothing else | 60,336 B | 1,104 B |
| frequency-calibration menu | 60,496 B | 944 B |
| scan ranges | 60,596 B | 844 B |
| audio bar | 60,640 B | 800 B |
| **all three (the Makefile defaults)** | **61,092 B** | **348 B** |
| SSTV, without AM fix | 61,240 B | 200 B |
| SSTV + frequency-calibration menu, without AM fix | 61,416 B | 24 B |
| SSTV, without AM fix and RSSI bar | 60,928 B | 512 B |
| SSTV + frequency-calibration menu, without AM fix and RSSI bar | 61,100 B | 340 B |
| SSTV + scan ranges, without AM fix and RSSI bar | 61,236 B | 204 B |
| SSTV + audio bar, without AM fix and RSSI bar | 61,320 B | 120 B |
| SSTV, without RSSI bar | 61,552 B | **112 B over** |
| SSTV + all three, without AM fix | 61,996 B | **556 B over** |

See the next section for the CW parts. Moving the SSB patch to a larger EEPROM
(≈7.7 KB freed) makes room for full CW, SSTV, the spectrum waterfall and the small
items together; the digital modes would then need about 2 KB more.

### CW transmit: parts and switches

`ENABLE_CEC_CWTX=1` turns CW transmit on. Three switches inside it choose the
optional parts; they do nothing while `ENABLE_CEC_CWTX=0`.

| Part | What it is | Switch | Flash |
|---|---|---|---|
| Keying | Modes CW (carrier), CWN, CWF (tone on FM); sidetone; WPM; TX hang time (`CW Dly`); key types keypad paddle / keypad straight (PTT + MENU), external paddle / straight key on the mic jack (ADC, calibrated by `CW AD1`–`AD4`); hold TX (key 4, EXIT) | always, with `ENABLE_CEC_CWTX` | +2,220 B |
| Keyed-character display | Turns the keyer timing back into letters and shows them while you send; auto space; key 1 saves the text as the DX call, key 2 clears, key 3 saves it as QSO text, key 5 inserts a space or toggles auto space. It shows what you key; it does not decode received audio. | `ENABLE_CEC_CW_DECODE` (default 1) | +804 B, 52 B RAM |
| Message memories | Sends stored text: `*` then 0–9 sends CW MSG 0–9; UP sends the DX call, DOWN your call; macros `<` `@` `#` in messages. Key 6 (send the saved QSO text) needs the display part too. | `ENABLE_CEC_CW_MEMORY` (default 1) | +628 B |
| Quick-send status panel | The `*` screen shows the DX call and which of the 10 messages are stored, which costs 10 EEPROM reads and two `sprintf` calls. Without it the screen shows a plain "SEND MSG: 0-9" prompt. | `ENABLE_CEC_CW_MEMORY_PANEL` (default 1) | +448 B |

The combinations, measured after change 8 (57,084 B without CW), with both key
types on. Changes 9 to 11 take another 600–640 B off each of these and the key
type sizes below.

| DECODE | MEMORY | Flash | vs. limit |
|---|---|---|---|
| 1 | 1 (+ panel, the default) | 61,008 B | 432 B free |
| 1 | 1 (plain screen) | 60,736 B | 704 B free |
| 1 | 0 | 60,244 B | 1,196 B free |
| 0 | 1 (+ panel) | 60,380 B | 1,060 B free |
| 0 | 1 (plain screen) | 59,932 B | 1,508 B free |
| 0 | 0 | 59,304 B | 2,136 B free |

Every combination now fits. Turning off the mic-jack key (below) saves another
648 B, or about 910 B with the display on: everything on with keypad keying only
is 60,096 B (1,344 B free).

#### Key types and calibration menu

Three more switches choose how you key. All default to 1 (no change), and at
least one of KEYPAD and EXTKEY must stay on.

| Switch | What it is |
|---|---|
| `ENABLE_CEC_CW_KEYPAD` | Key types K-PD / K-ST: PTT is dit (or the straight key), MENU is dah. Needs no extra hardware. |
| `ENABLE_CEC_CW_EXTKEY` | Key types E-PD / E-ST: paddle or straight key on the mic jack, read with the ADC. This also switches the mic-jack pin between UART and ADC, and starts TX by itself when the paddle is touched. |
| `ENABLE_CEC_CW_ADC_MENU` | Menu items `CW AD1`–`AD4`, which set the ADC thresholds for the mic-jack key. Without them the stored values are used, or the defaults 3390 / 3580 / 3680 / 3750 if none were stored, which suit the usual 10K / 20K resistor key. |

Measured with reduced CW (no display, memories with the plain screen):

| Build | Flash | vs. limit |
|---|---|---|
| All key types, calibration menu | 59,932 B | 1,508 B free |
| Keypad types off | 59,920 B | 1,520 B free |
| Calibration menu off | 59,776 B | 1,664 B free |
| Keypad types and calibration menu off | 59,764 B | 1,676 B free |
| Keypad keying only (external key off) | 59,284 B | 2,156 B free |
| Keypad keying only, memories off | 58,636 B | 2,804 B free |
| External key only, memories off | 59,272 B | 2,168 B free |

- **An external key type blocks the programming cable.** The mic-jack key and the
  cable's receive line share pin PA8. With E-PD or E-ST selected, using any CW mode
  switches the pin to the ADC, and it stays there after leaving CW, because
  `InitRX1Mode` looks only at the key type. The radio then no longer hears the PC
  until it is restarted outside a CW mode, or a keypad key type is chosen while in a
  CW mode. The original source does the same. Found by reading the code, not tried on
  a radio.
- The keypad key types cost almost nothing (two key reads); dropping them only
  makes sense to remove the choice.
- The external key costs 648 B in all: ADC reading, pin switching, the
  calibration menu (156 B) and the auto-start when the paddle is touched.
- With the external key off, the key type menu offers only K-PD and K-ST, and a
  stored external or PC key type is read as K-PD. With the keypad types off, a
  stored keypad type is read as E-PD.
- The `+PC` key type has no keying source in this build (`ceccat` is not linked);
  it now reads as "no key pressed".

Notes:

- The `CW_KEYTYPE_*` numbering in `ceccommon.h` (0 = keypad paddle … 4 = PC) is
  the one in use. The list in a comment in `ui/menu.c` is stale.
- The unused `CWMEM[5][35]` and `SendMorseString` cost nothing: LTO already drops
  them.
- The rest of the keying core includes `InitRX1Mode`/`SetRX1Mode` (about 300 B),
  which switch the mic-jack pin between UART and ADC for the external key, and the
  ADC key reader `GetCWKeyStatus` (224 B). Both now sit behind the key type
  switches above.

## Hardware test checklist for the changes made

- **Programming cable (change 11):** read the radio with CHIRP, change a channel,
  write it back, and check it. Do this with a keypad key type (K-PD or K-ST), or
  right after switching on outside CW: an external key type blocks the cable once a
  CW mode has been used (see the key types above). If a custom AES key was ever stored, check that
  the CW tone and HF dual settings now keep their values after power off and on.
- **Menu values (change 10):** step through every menu item, in and out of the
  sub-menu, and check each value is shown as before (On/Off items, TX power,
  backlight, side-key functions, F Lock, …).
- **I2C (change 9):** every I2C transfer goes through it. Check that settings
  and channels are read at power on and saved (EEPROM), that the keypad works
  (it shares the I2C pins), and that the SI4732 starts in every mode, including
  SSB (patch download).
- **Menu (change 8):** open each menu item and check it shows the current value;
  change a few (squelch, backlight, TX power, bandwidth, scan list, CW tone, HF
  dual volume) and check the change takes effect, that channel settings are kept
  on the channel and the rest after power off and on.
- **Settings (change 7):** change several menu settings, power off and on, and
  check they are kept; check that a radio with settings from the old firmware
  boots with the same settings.
- **Everything, once:** change 6 changes the generated code throughout the
  firmware. Do a general check: RX and TX on each band and mode, entering SSB
  (which loads the patch), menus, scanning, and saving and reloading settings.
- **Every screen and menu value:** all text formatting now goes through the new
  `sprintf`.
- **Anything that calculates:** the frequency display, step, battery voltage and
  percentage, and RSSI all use the new division routines.
- **Band switching and the SSB modes:** check band names, ranges, and the default
  mode per band.
- **HF connector on the former flashlight pin:** check that nothing on the connector
  changes when pressing the keys that used to toggle the flashlight.
- **Menu:** the VOX item is gone; check that the remaining menu items and their
  stored values are unaffected.
- **CW transmit (on by default):** keying with each key
  type, hold mode (key 4, EXIT), `*` then 0–9, UP/DOWN, and that the TX screen's
  help lines list only the keys the build has. Keyed-character display (keys 1,
  2, 3, 5, 6), the quick-send panel showing stored messages, and `CW AD1`–`AD4`.
- **Scan ranges, audio bar, frequency-calibration menu (on by default):** a range
  scan, the mic bar while transmitting, and that the calibration value survives a
  power cycle.

## Build notes

- The sources use Windows-style `#include "driver\x.h"` paths, so the tree only
  builds on Windows as is. Building on Linux needs the backslashes converted to
  forward slashes.
- Parallel experimental builds must not share `external/printf` object files. A
  shared `printf.o` built with other flags silently changed the LTO result by
  about 1 KB.
