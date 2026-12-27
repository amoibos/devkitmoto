/*-------------------------------------------------------------------------
   rect.c - draw a filled rectangle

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

/* Set some of the pixels in one column. */
static void
edge (unsigned char column, unsigned char y, unsigned char height, unsigned char mask)
{
  unsigned int x = (unsigned int) column << 3;

  moto_paint (column, y, 1, height);
  for (; mask; mask <<= 1, x++)
    if (mask & 0x80)
      for (unsigned char i = 0; i < height; i++)
        moto_pset (x, y + i);
}

void
moto_rect (unsigned int x, unsigned char y, unsigned int width, unsigned char height)
{
  unsigned int last;
  unsigned char c0, c1, m0, m1;

  if (x >= MOTO_WIDTH || y >= MOTO_HEIGHT || !width || !height)
    return;
  if (width > MOTO_WIDTH - x)
    width = MOTO_WIDTH - x;
  if (height > MOTO_HEIGHT - y)
    height = MOTO_HEIGHT - y;

  last = x + width - 1;
  c0 = x >> 3;
  c1 = last >> 3;
  m0 = 0xff >> ((unsigned char) x & 7);
  m1 = 0xff << (7 - ((unsigned char) last & 7));

  if (c0 == c1)
    {
      m0 &= m1;
      m1 = 0xff;
    }
  if (m0 != 0xff)
    edge (c0++, y, height, m0);
  if (m1 != 0xff)
    edge (c1--, y, height, m1);
  /* c1 may have become -1 */
  if ((signed char) c0 <= (signed char) c1)
    moto_fill (c0, y, c1 - c0 + 1, height, 0xff);
}
