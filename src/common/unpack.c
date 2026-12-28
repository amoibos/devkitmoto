/*-------------------------------------------------------------------------
   unpack.c - show pictures made by motopic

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

/* unplane.s */
const unsigned char *moto_unplane (unsigned char *screen, const unsigned char *data, unsigned char width, unsigned char height);
void moto_plane_select (unsigned char plane);

#if defined (__MOTO_MO5)
#define TYPE 0
#define VRAM ((unsigned char *) 0x0000)
#else
#define TYPE 1
#define VRAM ((unsigned char *) 0x4000)
#endif

unsigned char
moto_unpack (unsigned char column, unsigned char y, const unsigned char *picture)
{
  unsigned char width = picture[0], height = picture[1], type = picture[2];
  unsigned int offset = (unsigned int) y * 40 + column;

  if ((type & 0x7f) != TYPE)
    return 0;
  picture += type & 0x80 ? 35 : 3;
#if defined (__MOTO_TO8)
  moto_page_map ();
  picture = moto_unplane (MOTO_PLANE0 + offset, picture, width, height);
  moto_unplane (MOTO_PLANE1 + offset, picture, width, height);
  moto_page_unmap ();
#else
  moto_plane_select (1);
  picture = moto_unplane (VRAM + offset, picture, width, height);
  moto_plane_select (0);
  moto_unplane (VRAM + offset, picture, width, height);
  moto_plane_select (1);
#endif
  return 1;
}
