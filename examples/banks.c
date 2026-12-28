/* devkitMOTO example: keep pictures in the additional RAM, each key shows the next one */
#include <stdio.h>
#include <moto.h>
#include <motogfx.h>
#include <motobank.h>

#define PICTURES 4

static void wait (void)
{
  while (!moto_getkey ())
    ;
}

static void draw (unsigned char n)
{
  int i;

  moto_gfx_clear (MOTO_ATTR (MOTO_WHITE, MOTO_BLACK));
  moto_color (MOTO_RED + n, MOTO_BLACK);
  moto_rect (40 + n * 40, 40, 80, 60);
  moto_color (MOTO_WHITE, MOTO_BLACK);
  for (i = 0; i < 320; i += 40)
    moto_line (i, 199, 160, 110);
}

int main (void)
{
  unsigned char i;

  putchar (MOTO_CHAR_CLS);
  if (moto_bank_count () < PICTURES)
    {
      printf ("%u RAM BANKS, %u ARE NEEDED\n", moto_bank_count (), PICTURES);
      return 0;
    }
  while (moto_getkey ())
    ;

  /* Slow: calculate the pictures. A game would load them from a disk. */
  for (i = 0; i < PICTURES; i++)
    {
      draw (i);
      moto_screen_store (i);
    }
  moto_gfx_clear (MOTO_ATTR (MOTO_WHITE, MOTO_BLUE));
  wait ();

  for (i = 0; i < PICTURES; i++)
    {
      moto_screen_load (i);
      wait ();
    }

  putchar (MOTO_CHAR_CLS);
  putchar (MOTO_CHAR_CURSOR_ON);
  return 0;
}
