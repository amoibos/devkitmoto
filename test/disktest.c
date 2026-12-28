/* Read the files created by test/emu.py, print size and checksum. */
#include <stdio.h>
#include <moto.h>
#include <motodisk.h>

static unsigned char buffer[5200];

static void result (const char *name, unsigned int n)
{
  unsigned int i, a = 1, b = 0;

  for (i = 0; i < n; i++)
    {
      a += buffer[i];
      b = (b << 1 | b >> 15) ^ a;
    }
  printf ("%s %u %u %u\n", name, moto_disk_error, n, b);
}

static void load (const char *name)
{
  result (name, moto_load (name, buffer, 5100));
}

static void pieces (const char *name, unsigned int size)
{
  unsigned int n = 0, k;

  moto_open (name);
  while ((k = moto_read (buffer + n, size)))
    n += k;
  result (name, n);
}

int main (void)
{
  unsigned int i, n;
  unsigned char changed = 0;

  putchar (MOTO_CHAR_CLS);
  load ("LONG.DAT");
  load ("BLOCK.DAT");
  load ("a.b");
  load ("NAME");
  load ("EMPTY.DAT");
  load ("MISSING.DAT");
  pieces ("LONG.DAT", 100);
  pieces ("LONG.DAT", 300);

  /* Nothing may be written behind the buffer. */
  for (i = 0; i < sizeof (buffer); i++)
    buffer[i] = 0x5a;
  n = moto_load ("LONG.DAT", buffer, 300);
  for (i = 300; i < sizeof (buffer); i++)
    if (buffer[i] != 0x5a)
      changed = 1;
  result (changed ? "CHANGED" : "PART", n);

  moto_disk_drive = 1;
  load ("LONG.DAT");
  moto_disk_drive = 0;
  printf ("SECTOR %u\n", moto_disk_sector (0, 80, 1, buffer) != 0);
  return 0;
}
