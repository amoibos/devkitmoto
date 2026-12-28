/* devkitMOTO example: show a text file from the disk build/<model>/disk.fd */
#include <stdio.h>
#include <moto.h>
#include <motodisk.h>

static char text[64];

int main (void)
{
  unsigned int i, n;

  putchar (MOTO_CHAR_CLS);
  if (!moto_open ("HELLO.TXT"))
    while ((n = moto_read (text, sizeof (text))))
      for (i = 0; i < n; i++)
        putchar (text[i]);

  if (moto_disk_error == MOTO_DISK_NONE)
    printf ("NO DISK CONTROLLER\n");
  else if (moto_disk_error == MOTO_DISK_NOT_FOUND)
    printf ("HELLO.TXT IS NOT ON THE DISK\n");
  else if (moto_disk_error)
    printf ("DISK ERROR %u\n", moto_disk_error);
  return 0;
}
