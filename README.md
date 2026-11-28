# ANIME WARRIORS — PS2 Edition (Prototype v0.1)

Original PlayStation 2 homebrew fighting-game prototype.

## What is included
- PS2SDK C source using gsKit drawing primitives and libpad input.
- One player fighter vs a simple CPU opponent.
- Health and energy bars.
- Quick attack, heavy attack, and energy attack.
- Reset match with START.
- Makefile for a PS2DEV/PS2SDK environment.

## Important status
This is a **first playable 2D arena-combat prototype**, not the complete 3D game yet.
It has not been compiled in this environment, and no `.ELF` binary is included.
The final 3D models, animation system, sound, menu flow, character select, and full 3D camera are future milestones.

## Controls (PS2 controller)
- D-pad LEFT / RIGHT: move
- CROSS: quick attack
- SQUARE: heavy attack
- CIRCLE: energy attack
- START: reset match

## Build requirements
A working PS2DEV toolchain, PS2SDK, and gsKit installation are required.
Official project and setup documentation:
- https://ps2dev.github.io/
- https://ps2dev.github.io/ps2sdk/
- https://github.com/ps2dev/gsKit

The PS2DEV project documents Make-based builds and the `.elf` homebrew output format.
This project uses the standard PS2SDK sample Makefile includes.

## Build
From the project directory in a configured PS2DEV environment:

```sh
make
```

Expected output:
`anime_warriors.elf`

If the linker cannot find `-lgskit` or `-ldmakit`, verify that gsKit is installed and that `GSKIT` and its library paths are configured. Library layouts can differ between PS2DEV distributions.

## Testing
Test the resulting ELF in a PS2 emulator that supports homebrew ELF loading.
For a physical PS2, use a legitimate homebrew launch method compatible with your console setup (for example, Free McBoot/FreeHDBoot or another supported ELF launcher).

## Phone-only workflow
The source can be edited on Android. Building the PS2 toolchain on an Android phone is experimental and may fail due to host-toolchain assumptions, memory, storage, or package differences. This archive is source code, not an installable Android APK or a ready-to-run PS2 ELF.
