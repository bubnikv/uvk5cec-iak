# PC tests for the HF firmware

These compare a changed source file with an older version of itself on the PC. They
do not replace testing on a radio.

```bash
export ARM_BIN=/path/to/xpack-arm-none-eabi-gcc-13.3.1-1.1/bin
tests/run_all.sh             # working tree against the source before the optimization (f17c0a5)
tests/run_all.sh HEAD        # working tree against the last commit
N=1000 tests/run_all.sh      # fewer cases per run
```

They need Linux or WSL with `gcc`, `make`, `perl`, `python3` and `git`. The whole run takes about
half a minute on 16 threads. Everything is built in `~/hf-si4732-tests`, which can be
deleted at any time; nothing is written to the repository.

| Test | Compares |
|---|---|
| `settings` | `settings.c`: load, load + save, and save, against a simulated 8 KB EEPROM |
| `menu` | `app/menu.c`: showing and accepting every menu ID; all variables and calls made |
| `display` | `ui/menu.c`: every string `UI_DisplayMenu` prints, its position, and all variables |
| `i2c` | `driver/i2c.c`: the order of every register access and delay |
| `div` | `helper/aeabi_div.c` against the PC's `/` and `%` |
| `sprintf` | `helper/tiny_printf.c` against `external/printf`, with every format in the sources |

- The first four run in several build configurations (`config_vars` in `lib.sh`), and each
  also gets two planted bugs that it must notice. If a planted bug "does not apply", the
  source line it changes was rewritten: update the expression in that `run.sh`.
- A change that is meant to alter behaviour will show up as a difference.
- Both sides are built with `ENABLE_UART_AES_LOCK=1`, because older revisions always have
  the lock. The shipped default is 0.
- Functions the tested file calls are replaced by generated stubs (`gen_stubs.py`), so
  only the tested file is checked, not what it calls.

## Size measurements

```bash
tests/size.sh "default" "noam ENABLE_AM_FIX=0"   # flash, free space and RAM of each build
tests/symdiff.sh default noam                    # which symbols grew or shrank
```

Builds over the 60 KB limit still link here and show a negative "free". Measure a change
in several configurations: LTO also shifts the size of unrelated code by up to about
170 B, so a change that helps one build can cost another.
