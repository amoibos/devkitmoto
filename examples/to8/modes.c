/* devkitMOTO example for the TO8, TO8D and TO9+: video modes, palette and pages.
   Press a key for the next picture. */
#include <stdio.h>
#include <moto.h>
#include <motogfx.h>

/* 8 x 8 pixels with 4 colors: for each line, one byte of plane 0 and one of plane 1 */
static const unsigned char tile[] = {
  0xff, 0xff,  0x80, 0x81,  0xbc, 0x81,  0xa4, 0x99,
  0xa4, 0x99,  0xbc, 0x81,  0x80, 0x81,  0xff, 0xff
};

static void key (void)
{
  while (!moto_getkey ())
    ;
}

static void diagonal (unsigned int width, unsigned char color)
{
  unsigned char y;

  for (y = 100; y < 200; y++)
    {
      moto_plot (y - 100, y, color);
      moto_plot (width - 1 - (y - 100), y, color);
    }
}

int main (void)
{
  unsigned char i;

  while (moto_getkey ())
    ;
  moto_gfx_clear (MOTO_ATTR (MOTO_BLACK, MOTO_BLACK));
  moto_border (0);

  /* 16 colors: shades from dark blue to light yellow */
  moto_vsync ();
  for (i = 0; i < 16; i++)
    moto_palette (i, MOTO_RGB (i, i, i < 8 ? 4 + i / 2 : 15 - i / 2));
  moto_mode (MOTO_MODE_160X16);
  moto_box (0, 0, 40, 200, 0);
  for (i = 0; i < 16; i++)
    moto_box (4 + i * 2, 20, 2, 60, i);
  diagonal (160, 15);
  key ();

  /* 4 colors, each pixel can have any of them */
  moto_mode (MOTO_MODE_320X4);
  moto_box (0, 0, 40, 200, 0);
  moto_vsync ();
  moto_palette (0, MOTO_RGB (0, 0, 3));
  moto_palette (1, MOTO_RGB (2, 5, 8));
  moto_palette (2, MOTO_RGB (12, 8, 4));
  moto_palette (3, MOTO_RGB (15, 15, 10));
  for (i = 0; i < 4; i++)
    moto_box (4 + i * 8, 20, 8, 40, i);
  for (i = 0; i < 40; i++)
    moto_picture (i, 80, 1, 8, tile);
  diagonal (320, 2);
  key ();

  /* 2 colors, high resolution */
  moto_mode (MOTO_MODE_640X2);
  moto_box (0, 0, 40, 200, 0);
  moto_box (4, 20, 32, 40, 1);
  diagonal (640, 1);
  key ();

  /* Draw page 3 while page 0 is visible, then show it. */
  moto_mode (MOTO_MODE_320X4);
  moto_box (0, 0, 40, 200, 1);
  moto_page_draw (3);
  moto_box (0, 0, 40, 200, 2);
  moto_box (10, 50, 20, 100, 3);
  key ();
  moto_vsync ();
  moto_page_show (3);
  key ();
  moto_page_show (0);
  moto_page_draw (0);

  /* Two layers: the one in front is erased without changing the other one. */
  moto_mode (MOTO_MODE_OVERLAY2);
  moto_box (0, 0, 40, 200, 0);
  moto_plane_fill (5, 40, 20, 80, 1, 0xff);
  moto_plane_fill (15, 80, 20, 80, 0, 0xff);
  key ();
  moto_plane_fill (15, 80, 20, 80, 0, 0x00);
  key ();

  /* back to text */
  moto_mode (MOTO_MODE_320X16);
  moto_palette_reset ();
  moto_border (MOTO_CYAN);
  putchar (MOTO_CHAR_CLS);
  putchar (MOTO_CHAR_CURSOR_ON);
  return 0;
}
