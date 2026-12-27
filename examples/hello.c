/* devkitMOTO example: text output and keyboard */
#include <stdio.h>
#include <moto.h>

static char name[20];

int main (void)
{
  unsigned char n = 0;
  int c;

  putchar (MOTO_CHAR_CLS);
  printf ("HELLO FROM DEVKITMOTO\nYOUR NAME? ");

  while ((c = getchar ()) != '\n')
    if (n < sizeof (name) - 1)
      putchar (name[n++] = c);
  name[n] = 0;

  moto_beep ();
  printf ("\nHELLO %s, 6809 * 2 = %d\n", name, 6809 * 2);
  return 0;
}
