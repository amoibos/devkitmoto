/* devkitMOTO example: music with three voices, then a door made of noise */
#include <stdio.h>
#include <moto.h>
#include <motosnd.h>

static const struct { unsigned int melody, second, bass, ms; } music[] = {
  { MOTO_A * 2, MOTO_E,       MOTO_A / 2, 400 },
  { MOTO_E * 2, MOTO_C * 2,   MOTO_A / 2, 400 },
  { MOTO_F * 2, MOTO_C * 2,   MOTO_F / 2, 400 },
  { MOTO_C * 2, MOTO_A,       MOTO_F / 2, 400 },
  { MOTO_D * 2, MOTO_B,       MOTO_G / 2, 400 },
  { MOTO_B,     MOTO_G,       MOTO_G / 2, 400 },
  { MOTO_A,     MOTO_E,       MOTO_A / 4, 1200 }
};

static unsigned char door[4000];

int main (void)
{
  unsigned int i, random = 1;
  unsigned char level;

  putchar (MOTO_CHAR_CLS);
  if (!moto_dac_on ())
    {
      printf ("NO SOUND EXTENSION\n");
      return 0;
    }

  printf ("MUSIC\n");
  for (i = 0; i < sizeof (music) / sizeof (music[0]); i++)
    moto_tones (music[i].melody, music[i].second, music[i].bass, music[i].ms);

  /* Noise that becomes quieter. A game would load samples from a disk. */
  for (i = 0; i < sizeof (door); i++)
    {
      random = random & 1 ? random >> 1 ^ 0xb400 : random >> 1;
      level = 63 - i / 64;
      door[i] = random & 0x10 ? level : 0;
    }
  printf ("DOOR\n");
  moto_sample (door, sizeof (door), MOTO_SAMPLE_RATE (5000));

  moto_dac_off ();
  return 0;
}
