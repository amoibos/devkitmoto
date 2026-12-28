/* Write and read all banks, see test/emu.py. */
#include <stdio.h>
#include <string.h>
#include <moto.h>
#include <motobank.h>

static unsigned char buffer[256], copy[256];

static void pattern (unsigned char bank, unsigned char page)
{
  buffer[0] = buffer[100] = bank + 1;
  buffer[1] = buffer[255] = page ^ 0x55;
}

int main (void)
{
  unsigned char bank, page, count, wrong = 0;
  unsigned int i;

  putchar (MOTO_CHAR_CLS);
  count = moto_bank_count ();
  printf ("BANKS %u\n", count);

  for (i = 0; i < 256; i++)
    buffer[i] = i * 7;
  for (bank = 0; bank < count; bank++)
    for (page = 0; page < 64; page++)
      {
        pattern (bank, page);
        if (!moto_bank_write (bank, (unsigned int) page << 8, buffer, 256))
          wrong = 1;
      }
  for (bank = 0; bank < count; bank++)
    for (page = 0; page < 64; page += 3)
      {
        pattern (bank, page);
        if (!moto_bank_read (bank, (unsigned int) page << 8, copy, 256) || memcmp (buffer, copy, 256))
          wrong = 1;
      }
  printf ("CONTENT %u\n", wrong);

  /* All small sizes, nothing else is changed. */
  wrong = 0;
  if (count)
    for (i = 0; i <= 20; i++)
      {
        unsigned char k;
        memset (copy, 0xee, sizeof (copy));
        moto_bank_write (0, 1000, copy, 40);
        moto_bank_write (0, 1005, buffer, i);
        moto_bank_read (0, 1000, copy + 10, 30);
        for (k = 0; k < 60; k++)
          if (copy[k] != (k >= 15 && k < 15 + i ? buffer[k - 15] : 0xee))
            wrong = 1;
      }
  printf ("SIZES %u\n", wrong);

  /* One digit for each call, only the first three are possible. */
  printf ("LIMITS %u%u%u%u%u%u%u%u\n",
          moto_bank_write (0, 0x3fff, buffer, 1), moto_bank_read (0, 0x4000, copy, 0),
          moto_bank_write (0, 0, (void *) 0x9ff0, 16), moto_bank_write (0, 0x3fff, buffer, 2),
          moto_bank_read (0, 0x4001, copy, 1), moto_bank_write (count, 0, buffer, 1),
          moto_bank_write (0, 0, (void *) 0x9ff0, 17), moto_bank_read (0, 0, (void *) 0xdfff, 1));
  return 0;
}
