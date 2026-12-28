/*-------------------------------------------------------------------------
   plot.c - draw in all video modes of the TO8, TO8D and TO9+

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

extern unsigned char moto_current_mode;

/* The bytes of both planes for an area of one color */
static unsigned char value0, value1;
/* Planes that are used by the mode, bit 0 and 1 */
static unsigned char planes;

static void
values (unsigned char color)
{
  planes = 3;
  value0 = value1 = 0;
  switch (moto_current_mode)
    {
    case MOTO_MODE_320X4:
      if (color & 2)
        value0 = 0xff;
      if (color & 1)
        value1 = 0xff;
      break;
    case MOTO_MODE_160X16:
      value0 = value1 = (color & 0x0f) * 0x11;
      break;
    case MOTO_MODE_640X2:
      if (color)
        value0 = value1 = 0xff;
      break;
    case MOTO_MODE_PAGE1:
      planes = 1;
      if (color)
        value0 = 0xff;
      break;
    case MOTO_MODE_PAGE2:
      planes = 2;
      if (color)
        value1 = 0xff;
      break;
    case MOTO_MODE_OVERLAY2:
      if (color & 1)
        value0 = 0xff;
      if (color & 2)
        value1 = 0xff;
      break;
    case MOTO_MODE_OVERLAY4:
      if (color & 1)
        value0 = 0xf0;
      if (color & 2)
        value0 |= 0x0f;
      if (color & 4)
        value1 = 0xf0;
      if (color & 8)
        value1 |= 0x0f;
      break;
    default:
      value1 = MOTO_ATTR (color, color);
    }
}

void
moto_box (unsigned char column, unsigned char y, unsigned char width, unsigned char height, unsigned char color)
{
  values (color);
  if (planes & 1)
    moto_plane_fill (column, y, width, height, 0, value0);
  if (planes & 2)
    moto_plane_fill (column, y, width, height, 1, value1);
}

void
moto_plot (unsigned int x, unsigned char y, unsigned char color)
{
  unsigned char mask0, mask1, bit = (unsigned char) x & 7;
  volatile unsigned char *p;

  if (y >= MOTO_HEIGHT)
    return;
  mask0 = mask1 = 0x80 >> bit;
  switch (moto_current_mode)
    {
    case MOTO_MODE_160X16:
      mask0 = mask1 = 0;
      if (bit & 2)
        mask1 = bit & 1 ? 0x0f : 0xf0;
      else
        mask0 = bit & 1 ? 0x0f : 0xf0;
      x >>= 2;
      break;
    case MOTO_MODE_OVERLAY4:
      mask0 = mask1 = 0x88 >> (bit & 3);
      x >>= 2;
      break;
    case MOTO_MODE_640X2:
      if ((unsigned char) x & 8)
        mask0 = 0;
      else
        mask1 = 0;
      x >>= 4;
      break;
    case MOTO_MODE_PAGE1:
      mask1 = 0;
      x >>= 3;
      break;
    case MOTO_MODE_PAGE2:
      mask0 = 0;
      x >>= 3;
      break;
    case MOTO_MODE_320X4:
    case MOTO_MODE_OVERLAY2:
      x >>= 3;
      break;
    default:
      return;
    }
  if (x >= MOTO_COLUMNS)
    return;
  values (color);
  p = MOTO_PLANE0 + (unsigned int) y * MOTO_COLUMNS + x;
  moto_page_map ();
  p[0] = p[0] & ~mask0 | value0 & mask0;
  p[0x2000] = p[0x2000] & ~mask1 | value1 & mask1;
  moto_page_unmap ();
}