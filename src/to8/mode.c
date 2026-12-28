/*-------------------------------------------------------------------------
   mode.c - video mode and palette of the TO8, TO8D and TO9+

   Copyright (C) 2026, devkitMOTO contributors

   This library is free software; you can redistribute it and/or modify it
   under the terms of the GNU General Public License as published by the
   Free Software Foundation; either version 2, or (at your option) any
   later version.

   This library is distributed in the hope that it will be useful,
   but WITHOUT ANY WARRANTY; without even the implied warranty of
   MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
   GNU General Public License for more details.

   You should have received a copy of the GNU General Public License 
   along with this library; see the file COPYING. If not, write to the
   Free Software Foundation, 51 Franklin Street, Fifth Floor, Boston,
   MA 02110-1301, USA.

   As a special exception, if you link this library with other files,
   some of which are compiled with SDCC, to produce an executable,
   this library does not by itself cause the resulting executable to
   be covered by the GNU General Public License. This exception does
   not however invalidate any other reasons why the executable file
   might be covered by the GNU General Public License.
-------------------------------------------------------------------------*/

#include <motogfx.h>

#define PALETTE_DATA  (*(volatile unsigned char *) 0xe7da)
#define PALETTE_INDEX (*(volatile unsigned char *) 0xe7db)
#define VIDEO_MODE    (*(volatile unsigned char *) 0xe7dc)

unsigned char moto_current_mode;

void
moto_mode (unsigned char mode)
{
  moto_current_mode = mode;
  VIDEO_MODE = mode;
}

void
moto_palette (unsigned char color, unsigned int rgb)
{
  PALETTE_INDEX = color * 2;
  /* The index is incremented by each access. */
  PALETTE_DATA = (unsigned char) rgb;
  PALETTE_DATA = (unsigned char) (rgb >> 8);
}

void
moto_palette_load (const unsigned int *colors)
{
  unsigned char i;

  for (i = 0; i < 16; i++)
    moto_palette (i, colors[i]);
}

/* The colors of the TO7/70. Bit 12 makes black transparent if a video signal is mixed in. */
static const unsigned int initial[16] = {
  0x1000, 0x000f, 0x00f0, 0x00ff, 0x0f00, 0x0f0f, 0x0ff0, 0x0fff,
  0x0777, 0x033a, 0x03a3, 0x03aa, 0x0a33, 0x0a3a, 0x0ee7, 0x007b
};

void
moto_palette_reset (void)
{
  moto_palette_load (initial);
}