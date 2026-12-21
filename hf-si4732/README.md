# UV-K5 CEC HF (SI4732-A10) source

This folder is the **HF full-band receive** firmware line (`CEC_0.51HF`).

It is separate from the main CEC firmware in the repository root (`CEC_0.3V`).

## Hardware note

Requires the SI4732-A10 hardware modification (BK1080 removed / replaced).  
See: http://www.hamskey.com/

## Build

This tree reuses the parent `external/` directory.

**Recommended compiler:** xPack `arm-none-eabi-gcc`
[13.3.1-1.1](https://github.com/xpack-dev-tools/arm-none-eabi-gcc-xpack/releases/tag/v13.3.1-1.1).
It gives the smallest image: 61,092 of 61,440 bytes with the default features. xPack
GCC 10.3.1 and 14.2.1 also fit; GCC 12.3.1 does not. See
[doc/memory-optimization.md](../doc/memory-optimization.md).

### Windows (cmd)

```bat
mklink /J external ..\external
rem adjust to where you unpacked the compiler
set PATH=C:\xpack-arm-none-eabi-gcc-13.3.1-1.1\bin;%PATH%
set PATH=C:\Program Files (x86)\GnuWin32\bin;%PATH%
make
```

GNU Make from Strawberry Perl works too: add `C:\Strawberry\c\bin` to `PATH` instead of
the GnuWin32 folder and run `gmake`.

`firmware.packed.bin`, needed only by Quansheng's own upload program, is built when
Python and its `crcmod` module are installed (`pip install crcmod`).

### Linux / macOS

```bash
export PATH=/path/to/xpack-arm-none-eabi-gcc-13.3.1-1.1/bin:$PATH
ln -s ../external external
make
```

On Linux and macOS, first convert the backslashes in the `#include "driver\x.h"` paths
to forward slashes; the sources do not build there as they are.

The original source was verified to build on 2026-09-15 with GCC 10.3 (produces
`firmware.bin`). The current defaults were built with xPack GCC 13.3.1 on 2026-12-21, on
Windows (with `gmake` 4.4.1) and in WSL, giving identical `firmware.bin` files. They have
not been tested on a radio yet.
