/*-------------------------------------------------------------------------
   motogfx.h - graphics for Thomson MO and TO computers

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

#ifndef __MOTOGFX_H
#define __MOTOGFX_H 1

/* The screen has 320 x 200 pixels. Each group of 8 pixels (one byte, one of
   40 columns) shares an attribute: one color for set pixels (foreground) and
   one for cleared pixels (background). */
#define MOTO_WIDTH    320
#define MOTO_HEIGHT   200
#define MOTO_COLUMNS  40

/* Colors */
#define MOTO_BLACK          0
#define MOTO_RED            1
#define MOTO_GREEN          2
#define MOTO_YELLOW         3
#define MOTO_BLUE           4
#define MOTO_MAGENTA        5
#define MOTO_CYAN           6
#define MOTO_WHITE          7
#define MOTO_GRAY           8
#define MOTO_LIGHT_RED      9
#define MOTO_LIGHT_GREEN    10
#define MOTO_LIGHT_YELLOW   11
#define MOTO_LIGHT_BLUE     12
#define MOTO_LIGHT_MAGENTA  13
#define MOTO_LIGHT_CYAN     14
#define MOTO_ORANGE         15

/* The attribute with a foreground and a background color */
#if defined (__MOTO_MO5)
#define MOTO_ATTR(fg, bg) ((unsigned char) ((fg) << 4 | (bg)))
#define MOTO_FG 0xf0 /* bits of the foreground color */
#define MOTO_BG 0x0f /* bits of the background color */
#elif defined (__MOTO_TO770)
#define MOTO_ATTR(fg, bg) ((unsigned char) (((fg) & 7) << 3 | ((bg) & 7) | ((fg) & 8 ? 0 : 0x40) | ((bg) & 8 ? 0 : 0x80)))
#define MOTO_FG 0x78
#define MOTO_BG 0x87
#else
#error Define the computer using -D__MOTO_MO5 or -D__MOTO_TO770
#endif

/* The attribute used by the functions below */
extern unsigned char moto_attr;
#define moto_color(fg, bg) (moto_attr = MOTO_ATTR (fg, bg))

/* Clear all pixels, set all attributes, hide the cursor. Call this first. */
void moto_gfx_clear (unsigned char attr);

/* Set the color of the border. */
void moto_border (unsigned char color);

/* Wait for the start of the next vertical blanking (50 per second). */
void moto_vsync (void);

/* Pixels. Positions outside of the screen are ignored. */
void moto_pset (unsigned int x, unsigned char y);
void moto_preset (unsigned int x, unsigned char y); /* Clear, keep the attribute. */
unsigned char moto_point (unsigned int x, unsigned char y); /* 1 if set */

/* Line including both ends. Parts outside of the screen are not drawn. */
void moto_line (int x0, int y0, int x1, int y1);

/* Filled rectangle, limited to the screen */
void moto_rect (unsigned int x, unsigned char y, unsigned int width, unsigned char height);

/* Fast functions for whole bytes, x and width in columns (0 to 39). There are
   no checks: the area has to be inside of the screen, and not empty. */
/* Copy pixels, one line after the other. */
void moto_blit (unsigned char column, unsigned char y, unsigned char width, unsigned char height, const unsigned char *pixels);
/* Set all bytes to one value, e.g. 0 to erase. */
void moto_fill (unsigned char column, unsigned char y, unsigned char width, unsigned char height, unsigned char value);
/* Only set the attributes. */
void moto_paint (unsigned char column, unsigned char y, unsigned char width, unsigned char height);

/* Sprites: objects at any position that keep the background.

     static const unsigned char pixels[] = { ... };          bytes, one line after the other
     static unsigned char buffer[MOTO_SPRITE_BUFFER (2, 16)];
     static moto_sprite_t ship = MOTO_SPRITE (2, 16, pixels, 0, MOTO_ATTR (MOTO_WHITE, 0), MOTO_FG, buffer);

     moto_sprite_move (&ship, x, y);
     moto_vsync ();
     moto_sprite_show (&ship);
*/
typedef struct
{
  unsigned char width, height;  /* columns (8 pixels), lines; both at least 1 */
  const unsigned char *pixels;
  const unsigned char *mask;    /* Set bits hide the background. 0: use the pixels. */
  unsigned char attr;           /* Colors, written to each byte containing a part of the sprite. */
  unsigned char attr_mask;      /* The colors to write: MOTO_FG, MOTO_BG, both, or 0 for none.
                                   Only change it while the sprite is hidden. */
  unsigned char *buffer;        /* MOTO_SPRITE_BUFFER (width, height) bytes */

  /* for the library */
  unsigned char *new_address;
  unsigned char new_columns, new_lines;
  unsigned char *shown_address;
  unsigned char shown_columns, shown_lines;
} moto_sprite_t;

#define MOTO_SPRITE_BUFFER(width, height) (4 * ((width) + 1) * (height))
#define MOTO_SPRITE(width, height, pixels, mask, attr, attr_mask, buffer) \
  { width, height, pixels, mask, attr, attr_mask, buffer, 0, 0, 0, 0, 0, 0 }

/* Prepare the position. It can be partly or completely outside of the screen.
   Nothing is drawn yet, so this can be done before moto_vsync (). */
void moto_sprite_move (moto_sprite_t *sprite, int x, int y);
/* Draw at the last position given to moto_sprite_move (). Hides the sprite before. */
void moto_sprite_show (moto_sprite_t *sprite);
/* Restore the background. If sprites overlap, hide all of them in reverse
   order before showing them again. */
void moto_sprite_hide (moto_sprite_t *sprite);

#endif
