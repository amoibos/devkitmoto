/* devkitMOTO example: light pen. The blue lever opens and closes the door,
   elsewhere the pen draws points. Any key ends the program. */
#include <stdio.h>
#include <moto.h>
#include <motogfx.h>

#define LEVER_X 64
#define LEVER_Y 80
#define LEVER_SIZE 40

static void draw_door (unsigned char color)
{
  moto_color (color, MOTO_WHITE);
  moto_rect (200, 40, 64, 120);
}

int main (void)
{
  unsigned int x;
  unsigned char y, pressed, before = 0, open = 0;

  while (moto_getkey ())
    ;
  /* The pen needs a bright background. */
  moto_gfx_clear (MOTO_ATTR (MOTO_BLACK, MOTO_WHITE));
  moto_color (MOTO_BLUE, MOTO_WHITE);
  moto_rect (LEVER_X, LEVER_Y, LEVER_SIZE, LEVER_SIZE);
  draw_door (MOTO_RED);

  while (!moto_getkey ())
    {
      pressed = moto_pen_button ();
      if (pressed && !before && moto_pen (&x, &y))
        {
          if (x >= LEVER_X && x < LEVER_X + LEVER_SIZE && y >= LEVER_Y && y < LEVER_Y + LEVER_SIZE)
            {
              open = !open;
              draw_door (open ? MOTO_GREEN : MOTO_RED);
            }
          else
            {
              moto_color (MOTO_BLACK, MOTO_WHITE);
              moto_pset (x, y);
            }
        }
      before = pressed;
    }

  putchar (MOTO_CHAR_CLS);
  putchar (MOTO_CHAR_CURSOR_ON);
  return 0;
}
