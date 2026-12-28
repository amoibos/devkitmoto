/* devkitMOTO example: show pictures from the disk build/<model>/picture.fd.
   They are made from picture.png by bin/motopic, see the Makefile. Press a key
   for the second one, a part without dithering, and another one to end. */
#include <stdio.h>
#include <moto.h>
#include <motogfx.h>
#include <motodisk.h>

static unsigned char picture[6000];

static void wait (void)
{
  while (!moto_getkey ())
    ;
}

int main (void)
{
  putchar (MOTO_CHAR_CLS);
  if (!moto_load ("PICTURE.PIC", picture, sizeof (picture)))
    {
      if (moto_disk_error == MOTO_DISK_NONE)
        printf ("NO DISK CONTROLLER\n");
      else
        printf ("DISK ERROR %u\n", moto_disk_error);
      return 0;
    }

  moto_gfx_clear (MOTO_ATTR (MOTO_BLACK, MOTO_BLACK));
  moto_border (MOTO_BLACK);
#if defined (__MOTO_TO8)
  moto_palette_load (MOTO_PICTURE_PALETTE (picture));
#endif
  moto_unpack (0, 0, picture);
  wait ();

  if (moto_load ("PART.PIC", picture, sizeof (picture)))
    moto_unpack (8, 48, picture);
  wait ();

#if defined (__MOTO_TO8)
  moto_palette_reset ();
#endif
  moto_border (MOTO_CYAN);
  putchar (MOTO_CHAR_CLS);
  putchar (MOTO_CHAR_CURSOR_ON);
  return 0;
}
