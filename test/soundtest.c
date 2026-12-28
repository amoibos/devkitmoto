/* Play sounds that are analyzed by test/emu.py. */
#include <stdio.h>
#include <moto.h>
#include <motosnd.h>

static unsigned char ramp[1024];

static void wait (void)
{
  while (!moto_getkey ())
    ;
}

int main (void)
{
  unsigned int i;

  putchar (MOTO_CHAR_CLS);
  moto_tones (MOTO_A, 0, 0, 100); /* not on yet: no sound */
  printf ("DAC %u\n", moto_dac_on ());
  for (i = 0; i < sizeof (ramp); i++)
    ramp[i] = i >> 4;
  wait ();
  moto_sample (ramp, sizeof (ramp), MOTO_SAMPLE_RATE (8000));
  moto_sample (ramp + 1000, 0, 1);
  moto_dac (0);
  wait ();
  moto_tones (MOTO_A, 0, 0, 500);
  moto_tones (MOTO_A, 0, 0, 0);
  moto_dac (0);
  wait ();
  moto_tones (MOTO_C, MOTO_HZ (1000), MOTO_G * 2, 500);
  moto_dac (0);
  wait ();
  moto_dac_off ();
  printf ("DAC %u\n", moto_dac_on ());
  moto_dac_off ();
  return 0;
}
