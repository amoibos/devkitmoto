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
#elif defined (__MOTO_TO770) || defined (__MOTO_TO8)
#define MOTO_ATTR(fg, bg) ((unsigned char) (((fg) & 7) << 3 | ((bg) & 7) | ((fg) & 8 ? 0 : 0x40) | ((bg) & 8 ? 0 : 0x80)))
#define MOTO_FG 0x78
#define MOTO_BG 0x87
#else
#error Define the computer using -D__MOTO_MO5, -D__MOTO_TO770 or -D__MOTO_TO8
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

/* Show a picture made by bin/motopic. There are no checks of the position, the
   picture has to be inside of the screen. Returns 0 if it was made for the
   other family of computers (MO or TO), else 1. On the TO8, this draws into the
   page selected by moto_page_draw, and interrupts are disabled meanwhile. */
unsigned char moto_unpack (unsigned char column, unsigned char y, const unsigned char *picture);
/* Size of a picture in columns and lines */
#define MOTO_PICTURE_WIDTH(picture)  ((picture)[0])
#define MOTO_PICTURE_HEIGHT(picture) ((picture)[1])
/* Its 16 colors for moto_palette_load, only if it was made using -m to8. Color
   0 is black, 15 the brightest one. */
#define MOTO_PICTURE_PALETTE(picture) ((const unsigned int *) ((picture) + 3))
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

#if defined (__MOTO_TO8)
/* Only TO8, TO8D and TO9+: video modes, palette and pages.

   The functions above always draw into page 0, and need MOTO_MODE_320X16. The
   functions below draw into the page selected by moto_page_draw, in all modes. */

/* Video modes. They have 200 lines, and use the colors starting at 0. */
#define MOTO_MODE_320X16   0x00 /* two colors for each group of 8 pixels */
#define MOTO_MODE_320X4    0x21 /* 4 colors */
#define MOTO_MODE_160X16   0x7b /* 16 colors, pixels of double width */
#define MOTO_MODE_640X2    0x2a /* 2 colors */
#define MOTO_MODE_PAGE1    0x24 /* 320 pixels, only plane 0: color 0 or 1 */
#define MOTO_MODE_PAGE2    0x25 /* 320 pixels, only plane 1: color 0 or 2 */
#define MOTO_MODE_OVERLAY2 0x26 /* 320 pixels, plane 0 (color 1) in front of plane 1 (color 2) */
#define MOTO_MODE_OVERLAY4 0x3f /* 160 pixels, 4 layers: color 1 is in front, then 2, 3, 4 */
void moto_mode (unsigned char mode);

/* Palette: 16 of 4096 colors. red, green, blue: 0 to 15. Do this after
   moto_vsync, as it can disturb the picture. */
#define MOTO_RGB(red, green, blue) ((unsigned int) (blue) << 8 | (green) << 4 | (red))
void moto_palette (unsigned char color, unsigned int rgb);
void moto_palette_load (const unsigned int *colors); /* 16 colors */
void moto_palette_reset (void);                      /* the usual colors */

/* Pages: 0 and 3 can be used. Page 1 contains the program, page 2 the memory
   at 0xa000, including the stack. */
void moto_page_show (unsigned char page);
void moto_page_draw (unsigned char page);

/* Rectangle, x and width in columns (0 to 39) as for moto_fill. In the modes
   MOTO_MODE_OVERLAY..., each bit of the color sets or clears one layer: bit 0
   is the one in front. In MOTO_MODE_320X16, this is the background. */
void moto_box (unsigned char column, unsigned char y, unsigned char width, unsigned char height, unsigned char color);
/* Pixel, x: 0 to 159, 319 or 639. Not for MOTO_MODE_320X16, use moto_pset. */
void moto_plot (unsigned int x, unsigned char y, unsigned char color);
/* Copy a picture: for each line, the bytes of plane 0, then the bytes of plane 1. */
void moto_picture (unsigned char column, unsigned char y, unsigned char width, unsigned char height, const unsigned char *data);
/* Set all bytes of one plane to one value. */
void moto_plane_fill (unsigned char column, unsigned char y, unsigned char width, unsigned char height, unsigned char plane, unsigned char value);

/* Direct access to the page selected by moto_page_draw, only between
   moto_page_map and moto_page_unmap. Interrupts are disabled in between. Do
   not nest them, and do not call the functions above, or those of moto.h. */
#define MOTO_PLANE0 ((unsigned char *) 0x0000) /* pixels */
#define MOTO_PLANE1 ((unsigned char *) 0x2000) /* attributes in MOTO_MODE_320X16 */
void moto_page_map (void);
void moto_page_unmap (void);
#endif

#endif
