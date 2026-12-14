# psp-fps-overlay

A small PSP kernel plugin (`.prx`) I wrote to learn how low-level PSP programming and syscall hooking work on **ARK-4 Custom Firmware**. The idea is simple: hook `sceDisplaySetFrameBuf` and draw a real-time FPS counter and battery temperature directly onto the screen (VRAM).

> **Status:** The code compiles cleanly into `fps_overlay.prx` using `pspdev` and ARK-4 stubs, **but I haven't been able to test it on a real PSP yet** since I don't currently have a working console. Feel free to try it out or open an issue if something breaks!

## What it does

- **Syscall Hook:** Uses ARK-4's `sctrlHENFindFunction` and `sctrlHENPatchSyscall` to intercept `sceDisplaySetFrameBuf`.
- **Direct VRAM Drawing:** Renders a basic 8x8 bitmap font straight into the uncached frame buffer without heavy graphics libraries. Supports the main PSP pixel formats (`RGBA8888`, `RGB565`, `RGBA5551`, `RGBA4444`).
- **Lightweight:** Built in kernel mode (`USE_KERNEL_LIBC = 1`, `USE_KERNEL_LIBS = 1`) to keep memory usage as small as possible.

## Files in this repo

```text
psp-fps-overlay/
├── main.c                        # Main plugin code (hook logic + VRAM drawing)
├── exports.exp                   # Module exports
├── Makefile                      # Build rules for PSPSDK
├── include/                      # Headers needed from ARK-4
└── lib/
    └── libSystemCtrlForKernel.a  # Stub library for ARK-4 SystemControl functions
