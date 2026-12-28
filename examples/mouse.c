/* devkitMOTO example: mouse. A click on the blue lever opens and closes the
   door. Any key ends the program. */
#include <stdio.h>
#include <moto.h>
#include <motogfx.h>

/* in columns of 8 pixels, and lines */
#define LEVER_X 8
#define LEVER_Y 80
#define LEVER_W 5
#define LEVER_H 40

static const unsigned char arrow[] = {
  0x80, 0xc0, 0xe0, 0xf0, 0xf8, 0xfc, 0xfe, 0xf8, 0xd8, 0x8c, 0x0c, 0x06
};
static unsigned char buffer[MOTO_SPRITE_BUFFER (1, 12)];
static moto_sprite_t pointer = MOTO_SPRITE (1, 12, arrow, 0, MOTO_ATTR (MOTO_BLACK, 0), MOTO_FG, buffer);

/* The areas are drawn as background, so the pointer does not change their color. */
static void area (unsigned char x, unsigned char y, unsigned char w, unsigned char h, unsigned char color)
{
  moto_color (MOTO_BLACK, color);
  moto_fill (x, y, w, h, 0);
}

int main (void)
{
  unsigned int x;
  unsigned char y, column, buttons, before = 0, open = 0;

  if (!moto_mouse_on ())
    {
      putchar (MOTO_CHAR_CLS);
      printf ("NO MOUSE ON THIS COMPUTER\n");
      return 0;
    }
  while (moto_getkey ())
    ;
  moto_gfx_clear (MOTO_ATTR (MOTO_BLACK, MOTO_WHITE));
  area (LEVER_X, LEVER_Y, LEVER_W, LEVER_H, MOTO_BLUE);
  area (25, 40, 8, 120, MOTO_RED);

  while (!moto_getkey ())
    {
      if (!moto_mouse (&x, &y))
        continue;
      buttons = moto_mouse_buttons ();
      column = x >> 3;
      if (buttons && !before && column >= LEVER_X && column < LEVER_X + LEVER_W
          && y >= LEVER_Y && y < LEVER_Y + LEVER_H)
        {
          open = !open;
          moto_sprite_hide (&pointer);
          area (25, 40, 8, 120, open ? MOTO_GREEN : MOTO_RED);
        }
      before = buttons;
      moto_sprite_move (&pointer, x, y);
      moto_vsync ();
      moto_sprite_show (&pointer);
    }

  moto_mouse_off ();
  putchar (MOTO_CHAR_CLS);
  putchar (MOTO_CHAR_CURSOR_ON);
  return 0;
}
