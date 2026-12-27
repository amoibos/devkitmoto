/*-------------------------------------------------------------------------
   sprite.c - position of a sprite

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

#if defined (__MOTO_MO5)
#define VRAM 0x0000
#else
#define VRAM 0x4000
#endif

/* sprshift.s */
extern unsigned char *moto_shift_dst;
extern unsigned char moto_shift_width, moto_shift_first, moto_shift_full, moto_shift_last,
  moto_shift_lines, moto_shift_factor, moto_shift_invert;
void moto_sprite_shift (const unsigned char *src);
void moto_sprite_cover (unsigned char *buffer, unsigned int count);

void
moto_sprite_move (moto_sprite_t *s, int x, int y)
{
  unsigned char shift = (unsigned char) x & 7;
  int column = x >> 3;
  unsigned char lines = s->height, first = 0, skip = 0, full, last;

  s->new_columns = 0;
  if (column >= MOTO_COLUMNS || y >= MOTO_HEIGHT || y <= -(int) lines || column < -(int) s->width)
    return;

  if (y < 0)
    {
      skip = -y;
      lines -= skip;
      y = 0;
    }
  if (lines > MOTO_HEIGHT - y)
    lines = MOTO_HEIGHT - y;

  if (column < 0)
    {
      first = -column;
      column = 0;
    }
  full = s->width - first;
  last = shift != 0;
  if (full >= MOTO_COLUMNS - column)
    {
      if (full > MOTO_COLUMNS - column)
        full = MOTO_COLUMNS - column;
      last = 0;
    }
  if (!(full + last))
    return;

  s->new_address = (unsigned char *) (VRAM + y * MOTO_COLUMNS + column);
  s->new_lines = lines;
  s->new_columns = full + last;

  {
    unsigned int offset = (unsigned int) skip * s->width;

    moto_shift_width = s->width;
    moto_shift_first = first;
    moto_shift_full = full;
    moto_shift_last = last;
    moto_shift_factor = 0x80 >> shift;

    moto_shift_dst = s->buffer + 1;
    moto_shift_lines = lines;
    moto_shift_invert = 0;
    moto_sprite_shift (s->pixels + offset);

    if (!s->mask)
      moto_sprite_cover (s->buffer, (unsigned int) lines * s->new_columns);
    else
      {
        moto_shift_dst = s->buffer;
        moto_shift_lines = lines;
        moto_shift_invert = 0xff;
        moto_sprite_shift (s->mask + offset);
      }
  }
}