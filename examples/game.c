/* devkitMOTO example: catch the ball using a joystick or the cursor keys.
   The fire button changes the color. Another key ends the game. */
#include <stdio.h>
#include <moto.h>
#include <motogfx.h>

#define TOP     48              /* playing field */
#define BOTTOM  199

/* 16 x 16 pixels, two bytes per line */
static const unsigned char ship_pixels[] = {
  0x01, 0x80, 0x01, 0x80, 0x03, 0xc0, 0x03, 0xc0,
  0x06, 0x60, 0x06, 0x60, 0x0e, 0x70, 0x1f, 0xf8,
  0x3f, 0xfc, 0x7f, 0xfe, 0xff, 0xff, 0xff, 0xff,
  0xdb, 0xdb, 0x99, 0x99, 0x18, 0x18, 0x18, 0x18
};

/* Set bits are not transparent: also the window. */
static const unsigned char ship_mask[] = {
  0x01, 0x80, 0x01, 0x80, 0x03, 0xc0, 0x03, 0xc0,
  0x07, 0xe0, 0x07, 0xe0, 0x0f, 0xf0, 0x1f, 0xf8,
  0x3f, 0xfc, 0x7f, 0xfe, 0xff, 0xff, 0xff, 0xff,
  0xdb, 0xdb, 0x99, 0x99, 0x18, 0x18, 0x18, 0x18
};

static const unsigned char ball_pixels[] = { 0x3c, 0x7e, 0xdf, 0xbf, 0xff, 0xff, 0x7e, 0x3c };

static unsigned char ship_buffer[MOTO_SPRITE_BUFFER (2, 16)];
static unsigned char ball_buffer[MOTO_SPRITE_BUFFER (1, 8)];

static moto_sprite_t ship = MOTO_SPRITE (2, 16, ship_pixels, ship_mask, 0, MOTO_FG, ship_buffer);
static moto_sprite_t ball = MOTO_SPRITE (1, 8, ball_pixels, 0, MOTO_ATTR (MOTO_YELLOW, 0), MOTO_FG, ball_buffer);

static const unsigned char star_colors[] = { MOTO_WHITE, MOTO_CYAN, MOTO_GRAY, MOTO_GRAY };

/* Stars: at most one in each line, so sprites rarely recolor them. */
static void background (void)
{
  unsigned char column, y, random = 1;

  moto_gfx_clear (MOTO_ATTR (MOTO_WHITE, MOTO_BLACK));
  moto_border (MOTO_BLUE);
  for (y = TOP; y < 200; y += 2)
    {
      random = random * 141 + 3;
      column = random % MOTO_COLUMNS;
      random = random * 141 + 3;
      moto_color (star_colors[random & 3], MOTO_BLACK);
      moto_fill (column, y, 1, 1, 0x80 >> (random >> 5));
    }
  moto_color (MOTO_WHITE, MOTO_BLACK);
  moto_line (0, TOP - 2, 319, TOP - 2);
}

int main (void)
{
  int x = 152, bx = 40;
  int y = 120, by = 60;
  signed char dx = 3, dy = 2;
  unsigned char score = 0, key = 0, caught = 0, joy;

  while (moto_getkey ())
    ;
  background ();

  for (;;)
    {
      joy = moto_joystick (0);
      if (key == MOTO_KEY_LEFT)
        joy |= MOTO_JOY_LEFT;
      else if (key == MOTO_KEY_RIGHT)
        joy |= MOTO_JOY_RIGHT;
      else if (key == MOTO_KEY_UP)
        joy |= MOTO_JOY_UP;
      else if (key == MOTO_KEY_DOWN)
        joy |= MOTO_JOY_DOWN;
      else if (key)
        break;

      if (joy & MOTO_JOY_LEFT && (x -= 5) < 0)
        x = 0;
      if (joy & MOTO_JOY_RIGHT && (x += 5) > MOTO_WIDTH - 16)
        x = MOTO_WIDTH - 16;
      if (joy & MOTO_JOY_UP && (y -= 3) < TOP)
        y = TOP;
      if (joy & MOTO_JOY_DOWN && (y += 3) > BOTTOM - 15)
        y = BOTTOM - 15;
      ship.attr = joy & MOTO_JOY_FIRE ? MOTO_ATTR (MOTO_LIGHT_RED, 0) : MOTO_ATTR (MOTO_ORANGE, 0);

      bx += dx;
      by += dy;
      if (bx < 0 || bx > MOTO_WIDTH - 8)
        {
          dx = -dx;
          bx += 2 * dx;
        }
      if (by < TOP || by > BOTTOM - 7)
        {
          dy = -dy;
          by += 2 * dy;
        }

      /* Closer than 8 pixels? */
      if (bx > x - 16 && bx < x + 24 && by > y - 16 && by < y + 24)
        {
          if (++score == 32)
            break;
          caught = 1;
          bx = x < 160 ? 300 : 10;
          by = y < 120 ? 180 : 60;
        }

      /* 25 pictures per second. Drawing and moto_getkey () are slow, so they are
         done in different frames. */
      moto_sprite_move (&ship, x, y);
      moto_vsync ();
      moto_sprite_move (&ball, bx, by);
      key = moto_getkey ();
      moto_vsync ();
      if (caught)
        {
          moto_color (MOTO_GREEN, MOTO_BLACK);
          moto_fill (3 + score, 16, 1, 8, 0x7e);
          caught = 0;
        }
      moto_sprite_show (&ball);
      moto_sprite_show (&ship);
    }

  /* The data stays in memory: the next start must not restore this background. */
  moto_sprite_hide (&ship);
  moto_sprite_hide (&ball);

  /* back to text */
  moto_border (MOTO_CYAN);
  putchar (MOTO_CHAR_CLS);
  putchar (MOTO_CHAR_CURSOR_ON);
  return 0;
}