# 8-bity-3DS

a Gamego 8-bity on Nintendo 3DS.

## Overview

This repo contains a minimal 8-bit virtual machine core intended for eventual
integration with DevkitPro/3DS homebrew. The VM includes:

- 64KB RAM and 8 8-bit registers.
- A 999x999 offscreen framebuffer that is rendered via an 8x8 BIOS font.
- A BIOS boot screen and in-VM game selector.
- Base64 ROM loading with a small header check (`8B3D`).
- A square-wave audio generator helper.

The VM executes a tiny demo ROM that writes `READY` to the text framebuffer
(VIDEO_BASE = 0x9000).

## Build (host)

```bash
cc -std=c11 -O2 -Wall -Wextra -o 8bity src/main.c
```

The host build is used to validate the core logic. A future 3DS target will
replace the framebuffer and audio backends with DevkitPro/Citro3D bindings.
