/*-------------------------------------------------------------------------
   page.c - border color and video pages of the TO8, TO8D and TO9+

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

/* bits 0 - 3: border color, 4 - 5: ROM, 6 - 7: page that is shown */
#define SYS2  (*(volatile unsigned char *) 0xe7dd)
/* returns bits 4 - 7 of SYS2 */
#define SYS2R (*(volatile unsigned char *) 0xe7e4)

/* value of the cartridge register while drawing, see planes.s */
unsigned char moto_draw_page = 0x60;

static unsigned char border = MOTO_CYAN;

void
moto_border (unsigned char color)
{
  border = color & 0x0f;
  SYS2 = SYS2R & 0xf0 | border;
}

void
moto_page_show (unsigned char page)
{
  SYS2 = SYS2R & 0x30 | (unsigned char) (page << 6) | border;
}

void
moto_page_draw (unsigned char page)
{
  moto_draw_page = 0x60 | page;
}
