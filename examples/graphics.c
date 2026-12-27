/* devkitMOTO example: colors, lines, rectangles and a moving object */
#include <stdio.h>
#include <moto.h>
#include <motogfx.h>

/* 16 x 16 pixels, two bytes per line */
static const unsigned char ball[] = {
  0x07, 0xe0, 0x1f, 0xf8, 0x3f, 0xfc, 0x79, 0xfe,
  0x71, 0xfe, 0xe3, 0xff, 0xe7, 0xff, 0xff, 0xff,
  0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0x7f, 0xfe,
  0x7f, 0xfe, 0x3f, 0xfc, 0x1f, 0xf8, 0x07, 0xe0
};

int main (void)
{
  unsigned char i, column = 2, y = 120;
  signed char dc = 1, dy = 2;

  while (moto_getkey ())
    ;

  moto_gfx_clear (MOTO_ATTR (MOTO_WHITE, MOTO_BLACK));
  moto_border (MOTO_BLUE);

  /* All colors, as background and as foreground */
  for (i = 0; i < 16; i++)
    {
      moto_color (MOTO_BLACK, i);
      moto_fill (4 + i * 2, 8, 2, 16, 0x00);
      moto_color (i, MOTO_BLACK);
      moto_fill (4 + i * 2, 28, 2, 16, 0xaa);
    }

  moto_color (MOTO_YELLOW, MOTO_BLACK);
  for (i = 0; i <= 160; i += 16)
    moto_line (0, 50, i, 98);
  moto_color (MOTO_LIGHT_GREEN, MOTO_BLACK);
  moto_rect (203, 53, 90, 41);
  moto_color (MOTO_RED, MOTO_BLACK);
  moto_rect (221, 61, 54, 25);

  moto_color (MOTO_CYAN, MOTO_BLACK);
  moto_line (0, 102, 319, 102);
  moto_line (0, 199, 319, 199);

  moto_color (MOTO_ORANGE, MOTO_BLACK);
  moto_blit (column, y, 2, 16, ball);
  while (!moto_getkey ())
    {
      /* Erase and draw during the same blanking, to avoid flicker. */
      moto_vsync ();
      moto_vsync ();
      moto_fill (column, y, 2, 16, 0);
      column += dc;
      y += dy;
      moto_blit (column, y, 2, 16, ball);

      if (column == 0 || column == 38)
        dc = -dc;
      if (y < 106 || y > 180)
        dy = -dy;
    }

  /* back to text */
  moto_border (MOTO_CYAN);
  putchar (MOTO_CHAR_CLS);
  putchar (MOTO_CHAR_CURSOR_ON);
  return 0;
}