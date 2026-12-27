/* Draws a test picture. gfx.py does the same and compares the video memory. */
#include <stdio.h>
#include <moto.h>
#include <motogfx.h>

static const unsigned char pixels[] = { 0x81, 0x42, 0x24, 0x18, 0xff, 0x01 };

static const int lines[][4] = {
  {0, 0, 319, 199}, {319, 0, 0, 199}, {10, 50, 10, 10}, {5, 77, 300, 77}, {7, 7, 7, 7},
  {100, 190, 130, 20}, {130, 180, 20, 170}, {-20, 30, 50, 60}, {300, 100, 400, 230}, {50, -40, 60, 300}
};

static const struct { unsigned int x; unsigned char y; unsigned int w; unsigned char h; } rects[] = {
  {8, 8, 8, 8}, {3, 20, 2, 5}, {3, 30, 5, 3}, {8, 35, 3, 3}, {13, 40, 30, 7}, {16, 50, 30, 2}, {15, 55, 17, 2},
  {0, 60, 1, 1}, {319, 199, 1, 1}, {310, 190, 100, 100}, {0, 150, 320, 3}, {0, 160, 65535, 1}, {200, 0, 1, 255},
  {320, 0, 5, 5}, {0, 200, 5, 5}, {40, 40, 0, 5}, {40, 40, 5, 0}, {7, 90, 2, 4}, {312, 100, 8, 9}, {305, 110, 14, 3}
};

/* Sprites: one with a mask and both colors, one without a mask */
static const unsigned char big[] = {
  0xf0, 0x0f, 0x81, 0x18, 0x00, 0x00, 0x7e, 0x01, 0xff, 0xff, 0x00, 0x80, 0x55, 0xaa
};
static const unsigned char big_mask[] = {
  0xf8, 0x1f, 0xff, 0xff, 0x00, 0x00, 0x7e, 0x01, 0xff, 0xff, 0x01, 0xc0, 0x7f, 0xfe
};
static const unsigned char small[] = { 0x3c, 0x7e, 0xdb, 0xff, 0x01 };

static const int places[][2] = {
  {80, 60}, {97, 61}, {114, 62}, {131, 63}, {148, 64}, {165, 65}, {182, 66}, {199, 67},
  {-1, 90}, {-7, 100}, {-8, 110}, {-9, 120}, {-15, 130}, {-16, 140}, {-17, 145}, {-100, 50},
  {303, 90}, {304, 100}, {305, 110}, {311, 120}, {312, 130}, {313, 140}, {319, 150}, {320, 160}, {1000, 10},
  {30, -1}, {60, -3}, {90, -4}, {120, -5}, {150, -6}, {180, -7}, {210, -8}, {240, 193}, {256, 194}, {33, 199}, {64, 200},
  {-5, -2}, {315, 196}, {-32768, -32768}, {32767, 32767}, {8, 32767}, {8, -32768}, {32767, 8}, {-32768, 8}, {84, 64}, {90, 61}
};

static struct
{
  unsigned char start, big[MOTO_SPRITE_BUFFER (2, 7)], middle, small[MOTO_SPRITE_BUFFER (1, 5)], end;
} buffers = { 0x5a, {0}, 0x5a, {0}, 0x5a };

static moto_sprite_t s1 = MOTO_SPRITE (2, 7, big, big_mask, MOTO_ATTR (MOTO_LIGHT_BLUE, MOTO_YELLOW), MOTO_FG | MOTO_BG, buffers.big);
static moto_sprite_t s2 = MOTO_SPRITE (1, 5, small, 0, MOTO_ATTR (MOTO_LIGHT_GREEN, MOTO_BLACK), MOTO_FG, buffers.small);

static void sprites (void)
{
  unsigned char i;

  moto_sprite_hide (&s1); /* no effect */
  for (i = 0; i < sizeof (places) / sizeof (places[0]); i++)
    {
      moto_sprite_move (&s1, places[i][0], places[i][1]);
      moto_sprite_show (&s1);
      s1.shown_columns = 0; /* leave it on the screen */
      if (i & 1)
        s2.attr_mask = i & 2 ? MOTO_BG : 0;
      else
        s2.attr_mask = MOTO_FG;
      moto_sprite_move (&s2, places[i][0] + 5, places[i][1] + 4);
      moto_sprite_show (&s2);
      s2.shown_columns = 0;
    }
  /* This does not change the screen. */
  s2.attr_mask = MOTO_FG;
  for (i = 0; i < sizeof (places) / sizeof (places[0]); i++)
    {
      moto_sprite_move (&s1, places[i][0] + 3, places[i][1] + 2);
      moto_sprite_move (&s2, places[i][0], places[i][1]);
      moto_sprite_show (&s1); /* hides the previous one */
      moto_sprite_show (&s2);
      moto_sprite_hide (&s2);
      moto_sprite_hide (&s2);
    }
  moto_sprite_hide (&s1);
}

int main (void)
{
  unsigned char i;

  moto_gfx_clear (MOTO_ATTR (MOTO_WHITE, MOTO_BLUE));
  moto_border (MOTO_LIGHT_RED);
  moto_border (MOTO_GREEN);

  /* default attribute */
  moto_pset (0, 0);
  moto_pset (319, 199);

  for (i = 0; i < 16; i++)
    {
      moto_color (i, 15 - i);
      moto_paint (i * 2, 120, 2, 8);
      moto_pset (i * 17 + 3, 130 + i);
    }

  moto_color (MOTO_ORANGE, MOTO_GRAY);
  for (i = 0; i < sizeof (rects) / sizeof (rects[0]); i++)
    moto_rect (rects[i].x, rects[i].y, rects[i].w, rects[i].h);

  moto_color (MOTO_LIGHT_CYAN, MOTO_RED);
  for (i = 0; i < sizeof (lines) / sizeof (lines[0]); i++)
    moto_line (lines[i][0], lines[i][1], lines[i][2], lines[i][3]);

  moto_blit (38, 100, 2, 3, pixels);
  moto_blit (0, 197, 1, 3, pixels);
  moto_fill (20, 60, 3, 4, 0x5a);
  moto_fill (0, 199, 40, 1, 0xf0);

  /* outside of the screen */
  moto_pset (320, 0);
  moto_pset (0, 200);
  moto_pset (65535, 255);
  moto_preset (320, 199);

  moto_color (MOTO_BLACK, MOTO_BLACK);
  moto_preset (12, 45);
  moto_preset (160, 151);

  putchar (moto_point (12, 45) + '0');
  putchar (moto_point (14, 45) + '0');
  putchar (moto_point (161, 151) + '0');
  putchar (moto_point (320, 199) + '0');
  putchar (moto_point (0, 200) + '0');
  sprites ();
  putchar (buffers.start == 0x5a && buffers.middle == 0x5a && buffers.end == 0x5a ? 'B' : 'b');
  putchar (moto_joystick (0) + '0');
  putchar (moto_joystick (1) + '0');
  return 0;
}