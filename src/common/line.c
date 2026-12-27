/*-------------------------------------------------------------------------
   line.c - draw a line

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

void
moto_line (int x0, int y0, int x1, int y1)
{
  int dx = x1 - x0, dy = y1 - y0;
  signed char sx = 1, sy = 1;
  int err;

  if (dx < 0)
    {
      dx = -dx;
      sx = -1;
    }
  if (dy < 0)
    {
      dy = -dy;
      sy = -1;
    }
  err = (dx > dy ? dx : -dy) / 2;

  for (;;)
    {
      int e = err;

      if ((unsigned int) y0 < MOTO_HEIGHT)
        moto_pset (x0, y0);
      if (x0 == x1 && y0 == y1)
        return;
      if (e > -dx)
        {
          err -= dy;
          x0 += sx;
        }
      if (e < dy)
        {
          err += dx;
          y0 += sy;
        }
    }
}
