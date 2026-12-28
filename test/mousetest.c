/* Print position and buttons until a key is pressed, see test/emu.py. */
#include <stdio.h>
#include <moto.h>

int main (void)
{
  unsigned int x = 0;
  unsigned char y = 0, before, on;

  putchar (MOTO_CHAR_CLS);
  before = moto_mouse (&x, &y) | moto_mouse_buttons ();
  on = moto_mouse_on ();
  printf ("MOUSE %u %u\n", before, on);
  if (!on)
    return 0;
  while (!moto_getkey ())
    ;
  before = moto_mouse (&x, &y);
  printf ("%u %u %u %u\n", before, x, y, moto_mouse_buttons ());
  moto_mouse_off ();
  printf ("%u %u\n", moto_mouse (&x, &y), moto_mouse_buttons ());
  return 0;
}
