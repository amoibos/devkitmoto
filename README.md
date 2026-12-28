# devkitMOTO

C development kit for the Thomson **MO** and **TO** home computers, based on
the mc6809 port of SDCC. SDCC provides the compiler, assembler, linker and C
library; devkitMOTO provides everything that depends on the computer: startup
code, memory layout, functions using the monitor ROM, and file formats.

## Computers

There are two families, which are not compatible with each other. All of them
have a 6809 or 6809E, for which the same code is generated.

| Family | Computers | Status |
|---|---|---|
| MO | MO5 | `MODEL=mo5`, tested in the emulators DCMOTO (MO5 v1.1) and Theodore |
| MO | MO5E, MO5NR | variants of the MO5; `MODEL=mo5`, tested in DCMOTO (MO5NR: BASIC 1.0, menu item 2) |
| MO | MO6, Olivetti Prodest PC128 | `MODEL=mo5` programs work in BASIC 1.0 (menu item 2), tested in DCMOTO and Theodore; not in BASIC 128 |
| TO | TO7/70 | `MODEL=to770`, cartridge tested in DCMOTO and Theodore, cassette (needs the BASIC cartridge) in Theodore |
| TO | TO8 | `MODEL=to770` programs work in BASIC 1.0 (key C), cassette tested in DCMOTO and Theodore |
| TO | TO8D, TO9, TO9+ | `MODEL=to770` programs work in BASIC 1.0 (key C, TO9: E), cassette tested in Theodore |
| TO | TO8, TO8D, TO9+ | `MODEL=to8`: the same, with their video modes, palette and pages. BASIC 1.0 (key C), cassette tested in Theodore |
| TO | TO7 | not supported: without memory expansion, its RAM ends at 0x7fff |

Nothing was tested on a real computer yet.

One build is made per `MODEL`. Programs only use `moto.h` and the C library,
so the same source can be built for further models once they are added:

* another computer of a known family: `src/<family>/crt0_<model>.s` and its
  addresses in the `Makefile`

## Use

    make                  # library, tools, examples
    make PROG=dir/game    # also build dir/game.c
    make MODEL=to770 rom  # for the TO7/70, including cartridges
    make MODEL=to8        # for the TO8, TO8D and TO9+
    make test             # run the tests in the simulator uCsim

devkitMOTO does not contain SDCC. It needs an SDCC with the mc6809 port, which is not part of the
official releases yet. `make` uses the SDCC in the `PATH`, or `SDCC=path/bin/`.

On Windows, `build.ps1` does this. It also needs MSYS2 with make, gcc and python (for the tests). Give the
directories using `-Sdcc` and `-Msys`, or write them to `local.ps1`, see the comment in `build.ps1`:

    .\build.ps1
    .\build.ps1 C:/path/game
    .\build.ps1 -Model to770
    .\build.ps1 -Model to8
    .\build.ps1 -Test

The results are `build/<model>/<name>.k7` (cassette) and `build/<model>/<name>.bin`
(format of `LOADM`, for floppy disk tools). In BASIC, load the cassette using
`LOADM` and start the program using `EXEC`.

The TO7/70 has no built-in BASIC: `LOADM` needs the BASIC cartridge. Without it,
use `build/to770/<name>.rom`, a MEMO7 cartridge of 16 KB that appears in the start
menu, copies the program into the RAM and runs it. After `main()` has
returned, the next key resets the computer. The program can have up to about 16000 bytes in this case.

On the MO6 and PC128, choose BASIC 1.0 (menu item 2) first. BASIC 128 uses the
memory at 0x2600 itself: on the MO6, `LOADM` resets the computer there.

On the TO8, TO8D, TO9 and TO9+, BASIC looks for a program on the cassette when it starts and
shows `?FM Error In 0`. Rewind the cassette before `LOADM`.

Projects with several modules can call SDCC directly. The SDCC programs have
to be in the `PATH`:

    sdcc -mmc6809 --no-std-crt0 -Iinclude -c main.c
    sdcc -mmc6809 -Iinclude -c other.c
    sdcc -mmc6809 --no-std-crt0 --code-loc 0x2600 --data-loc 0 \
         lib/mo5/crt0.rel main.rel other.rel lib/mo5/moto.lib -o game.ihx
    bin/motobin -e 0x2600 -n GAME game.ihx game.k7

`--no-std-crt0` is needed for the module containing `main()` and for linking.
`crt0.rel` has to be the first file. For the TO7/70, use 0x7000 instead of 0x2600,
`lib/to770`, and the option `-m to` of `motobin`.

## MO5 memory

| Address | Use |
|---|---|
| 0x0000 - 0x1f3f | screen |
| 0x2000 - 0x25ff | monitor and BASIC |
| 0x2600 - | program, followed by its data |
| - 0x9fff | stack, growing down |

## TO7/70 memory

| Address | Use |
|---|---|
| 0x0000 - 0x3fff | cartridge |
| 0x4000 - 0x5f3f | screen |
| 0x6000 - 0x6fff | monitor and BASIC |
| 0x7000 - | program, followed by its data |
| - 0xdfff | stack, growing down. BASIC has its stack here, too, and the program continues to use it |

The addresses were determined using BASIC 1.0 of the TO8, where BASIC programs start
at about 0x6620. 0x7000 leaves some space for other versions.

## Return to BASIC

When `main()` returns, the program returns to BASIC and can be started again.

## Functions

* `putchar`: writes to the screen, `\n` starts a new line. Used by `printf`.
* `getchar`: waits for a key, does not echo, returns enter as `\n`.
* `moto_getkey`: returns 0 if there is no key.
* `moto_beep`: short beep.
* `moto_joystick`: directions and button of joystick 0 or 1, see `MOTO_JOY_...` in `moto.h`.

## Graphics

`motogfx.h` provides 320 x 200 pixels with 16 colors, using the same functions on
all supported computers. See `examples/graphics.c`.

* `moto_gfx_clear`: empty screen, call this first. `moto_border`: border color.
* `moto_color (fg, bg)`: colors used by the following functions
* `moto_pset`, `moto_preset`, `moto_point`: set, clear, read a pixel
* `moto_line`, `moto_rect`: line, filled rectangle
* `moto_blit`, `moto_fill`, `moto_paint`: copy pixels, fill, or only set the colors,
  in units of 8 pixels horizontally. They are fast, but do not check the position.
* `moto_vsync`: wait for the vertical blanking

The hardware stores one foreground and one background color for each group of 8
pixels in a line, so drawing also changes the color of its neighbors. The
colors have the same numbers on MO and TO. Modules using `motogfx.h` have to be
compiled with `-D__MOTO_MO5`, `-D__MOTO_TO770` or `-D__MOTO_TO8`; the `Makefile` does this.

The graphics were tested in DCMOTO on the MO5, MO5E, MO5NR and TO7/70, and in Theodore on all
computers marked as tested there above. The border color is set by a different register on the MO6, PC128, TO8
and TO9; `moto_border` recognizes the computer by the byte at 0xfff0 of the monitor ROM.

`moto_vsync` waits for a bit more than a frame at most. Theodore 3.2 does not have the
blanking register on the TO7/70, so movements are not synchronized there.

To end `examples/graphics.c` in DCMOTO, press a real key: on the TO7/70, the keyboard
simulation of DCMOTO ("Simuler le clavier") hung while the example was running.

To return to text, write `MOTO_CHAR_CLS` and `MOTO_CHAR_CURSOR_ON` using `putchar`.

Interrupt handlers are not supported yet, other video modes only on the TO8, TO8D and TO9+.

## Pictures

`bin/motopic` converts PNG files. For each group of 8 pixels in a line, it chooses the two colors that fit
best, uses ordered dithering, and packs the result. See `examples/picture.c`, which loads its pictures from a disk.

    bin/motopic -m to8 -s 256x160 -o preview.png photo.png scene.pic
    bin/motopic -m to8 -s 256x160 -r 64,48,32,40 -p scene.pic photo2.png door.pic

* `-m mo5`, `-m to770`, `-m to8`: the computer. `to8` also chooses the best colors for each picture.
* `-s`: size, up to 320x200. `-r x,y,width,height`: only a part, e.g. to open a door in a picture that is
  already shown. On the TO8, `-p` uses the colors of that picture.
* `-d 0`: no dithering, e.g. for drawings. `-o`: preview as PNG
* `moto_unpack (column, y, picture)` shows a picture. On the TO8, call
  `moto_palette_load (MOTO_PICTURE_PALETTE (picture))` before.

The example needs 3.9 KB (MO5, TO7/70) or 4.7 KB (TO8) for 320 x 200 pixels instead of 16 KB. The TO8 has no
dark shades between black and about 40 % brightness, so dark parts are a mixture with black there.

The pictures were compared with the previews in Theodore, on all computers with a disk controller there, which
excludes the TO7/70.
## Video modes of the TO8, TO8D and TO9+

With `MODEL=to8`, `motogfx.h` has additional functions, see `examples/to8/modes.c`. The programs
do not work on the TO7/70, and were not made for the TO9. The memory is used as on the TO7/70.
Cartridges (`.rom`) are built as well, but were not tested on these computers.

* `moto_mode`: 320 x 200 with 4 colors, 160 x 200 with 16 or 640 x 200 with 2, without the
  limit of two colors in 8 pixels; also modes with 2 or 4 layers, each of them having one color
* `moto_palette`, `moto_palette_load`, `moto_palette_reset`: 16 of 4096 colors, see `MOTO_RGB`
* `moto_page_draw`, `moto_page_show`: draw into a page that is not visible, then show it.
  Only the pages 0 and 3 are free.
* `moto_box`, `moto_plot`, `moto_picture`, `moto_plane_fill`: draw in all of these modes
* `moto_page_map`, `moto_page_unmap`: direct access to both planes of a page. This replaces the ROM
  at 0x0000, so interrupts are disabled in between: without that, the TO8 was reset in Theodore.

The functions described above and the sprites always use page 0 and need `MOTO_MODE_320X16`.
Before returning to BASIC, select this mode and page 0, and call `moto_palette_reset`.

The modes with 4, 16 and 2 colors, the palette and the pages were tested in Theodore, comparing each
pixel. Theodore cannot show the modes with layers (`MOTO_MODE_PAGE1`, `PAGE2`, `OVERLAY2`, `OVERLAY4`):
they follow the source code of MAME and their picture was not checked yet.

## Sprites

Sprites are objects at any pixel position that keep the background, see `examples/game.c`.
They can be partly or completely outside of the screen.

* `MOTO_SPRITE (width, height, pixels, mask, attr, attr_mask, buffer)`: initializes a
  `moto_sprite_t`. The width is in units of 8 pixels. The buffer has
  `MOTO_SPRITE_BUFFER (width, height)` bytes. Set bits of the mask hide the background; without
  a mask, only the pixels of the sprite do. `attr_mask` selects the colors to change, usually `MOTO_FG`.
* `moto_sprite_move`: prepares a position, does not draw. Do this before `moto_vsync`.
* `moto_sprite_show`: hides the sprite at its old position, draws it at the new one
* `moto_sprite_hide`: restores the background

If sprites overlap, hide all of them in reverse order, then show them again. Hide them
before drawing something else at their position.

The computers have no sprite hardware, so the time is limited. A frame has 20000 cycles, the
blanking about 7000 of them. For 16 x 16 pixels that are not at a multiple of 8, `moto_sprite_show`
needs about 7000 cycles, and `moto_sprite_move` the same with a mask (measured on the MO5 in Theodore).
What is drawn after the blanking can flicker if it is near the top of the screen: start with the
upper sprites, or keep that part free. `moto_getkey` is slow as well: about 7000 cycles.

## Joysticks

All directions and the button were tested in `examples/game.c` in DCMOTO on the MO5, MO5E, MO5NR and
TO7/70 (Ctrl + cursor keys, Ctrl + space), and in Theodore. The cursor keys also move the ship. If you
hold one down, it keeps moving on the MO5, MO5E and MO5NR; on the TO7/70 it moved only one step.

The MO5 and the TO7/70 need the extension for games and music. `moto_joystick` returns 0
if it does not find one; this was tested in DCMOTO with the extension switched off, and by
changing Theodore, which always has it. The keyboard cannot
replace it completely: `moto_getkey` returns single characters, e.g. `MOTO_KEY_LEFT`.

## Light pen

* `moto_pen (&x, &y)`: position of the pen, returns 0 if it does not see the screen
* `moto_pen_button`: returns 1 while the pen is pressed

See `examples/pen.c`: a lever opens a door. Both functions use the monitor. A real pen only sees bright
colors, so the areas to touch should not be black. Reading the position takes up to two frames, so first
wait for the button. In the mode with 640 pixels of the TO8, x is 0 to 639.

This was tested in Theodore on all computers except for the mode with 640 pixels. Theodore replaces the
part of the monitor that measures the position, so the brightness and the time were not tested.

## Mouse

On the MO6, PC128, TO8, TO8D and TO9+, see `examples/mouse.c`:

* `moto_mouse_on`: call this first. Returns 0 if the computer does not support a mouse.
* `moto_mouse (&x, &y)`: position, starting in the center of the screen
* `moto_mouse_buttons`: bit 0: first button, bit 1: second button
* `moto_mouse_off`: call this at the end

The mouse uses the connector of the joysticks, so do not call `moto_joystick` while it is on. The
computer cannot find out whether a mouse is connected. The MO5 and TO7/70 have no mouse routines in the
monitor, and the mouse of the TO9 has its own connector: `moto_mouse_on` returns 0 there.

This was tested in Theodore, which replaces the routines of the monitor. The original routines of the TO8
and TO9+ were tested using a modified Theodore with the mouse signals described in the source code of MAME.
Those of the MO6 and PC128 were not, and no real mouse was tested.

## Sound

Besides `moto_beep`, `motosnd.h` plays sounds using the 6 bit DAC, see `examples/sound.c`. The DAC is part of
the extension for games and music on the MO5, TO7/70 and TO9, and built into the other computers.

* `moto_dac_on`: call this first. Returns 0 without a DAC. `moto_dac_off`: call this at the end
* `moto_tones (tone1, tone2, tone3, ms)`: three square waves, using notes (`MOTO_A * 2`) or `MOTO_HZ (440)`
* `moto_sample (samples, count, delay)`: samples of one byte each, 0 to 63, see `MOTO_SAMPLE_RATE`
* `moto_dac (level)`: only set the level

There is no sound hardware except for the DAC: the CPU is busy until a sound ends, and interrupts are disabled.
One second at 8000 Hz needs 8000 bytes. The DAC and the mouse cannot be used at the same time.

The samples, the frequency and duration of tones, and chords were checked in Theodore on all computers. The
direction register of the PIA and a TO9 without the extension were tested using a modified Theodore.

## RAM banks

`motobank.h` uses the RAM that is not visible to a program, in banks of 16 KB. A bank can store one
screen of 320 x 200 with its colors, see `examples/banks.c`.

* `moto_bank_count`: number of free banks
* `moto_bank_write`, `moto_bank_read`: copy from or to a bank, also directly from or to the screen
* `moto_screen_store`, `moto_screen_load`: copy the whole screen (page 0)

| Computer | Free banks |
|---|---|
| TO7/70 | 1, with the extension of 64 KB: 5 |
| TO8, TO8D, TO9, TO9+ with `MODEL=to770` | 5 |
| TO8, TO8D, TO9+ with `MODEL=to8` | 12 with 256 KB, 28 with 512 KB |
| MO | 0: not supported yet |

The banks are visible at 0xa000, where the stack is. So the program cannot use them directly: the
functions copy up to 256 bytes at once, with interrupts disabled. The program and its static data have to
end below 0xa000, otherwise `moto_bank_count` returns 0. Local variables cannot be copied.
Memory used by BASIC or a RAM disk in these banks is overwritten.

This was tested in Theodore on all TO computers above. It always has the maximum of RAM and does not
distinguish the data and direction registers of the PIA, which select the bank on the TO7/70 and TO9. Both
were tested using a modified Theodore that follows the source code of MAME.

## Floppy disks

`motodisk.h` reads files from disks with the format of BASIC and 256 bytes per sector (double
density), see `examples/disk.c`. Writing is not supported.

* `moto_load (name, buffer, size)`: loads a file, returns the number of bytes
* `moto_open`, `moto_read`: read a file in parts. Only one file can be open.
* `moto_disk_sector (drive, track, sector, buffer)`: reads one sector of 256 bytes
* `moto_disk_error`: 0 or the error, e.g. `MOTO_DISK_NONE` without a disk controller
* `moto_disk_drive`: 0 and 1 are the two sides in the first drive, 2 and 3 those in the second one

The functions for files need about 540 bytes of RAM. `bin/motodisk` creates a disk image of 320 KB per side:

    bin/motodisk game.fd TITLE.DAT=title.bin level1.dat -1 more.dat

`-1` puts the following files on the second side. The program itself still has to be started from a cassette
or cartridge: the images cannot be used to start the computer. To try the example, load
`build/<model>/disk.k7` and insert `build/<model>/disk.fd`.

This was tested in Theodore on the MO5, MO6, PC128, TO8, TO8D, TO9 and TO9+. BASIC 512 of the TO8
lists the files of an image correctly, too. Theodore has no disk controller for the TO7/70, so only the
message for a missing controller was tested there. DCMOTO and devices replacing the drive (e.g. SDDRIVE)
were not tested.

## Test in an emulator

`test/emu.py` runs all examples in [Theodore](https://github.com/Zlika/theodore) without a
window, presses keys, moves the joystick, listens to the beep and checks each pixel of the picture, on
all computers marked as tested in Theodore above. Build
its libretro core (tested: version 3.2), build all models of devkitMOTO, then:

    THEODORE=path/theodore_libretro.dll make emutest

On Windows: `.\build.ps1 -Emu`, with the core anywhere below `emulators`. Pictures are
written to `build/emu`. Theodore is based on emulators of the author of DCMOTO, so the two are not
independent of each other.

## License

The library is licensed under the GPL version 2 or later, with an exception
that allows linking with programs under any license. The tools are licensed
under the GPL version 2 or later. See the source files.
