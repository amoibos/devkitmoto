/*-------------------------------------------------------------------------
   file.c - read files from a floppy disk

   Copyright (C) 2026, devkitMOTO contributors

   This library is free software; you can redistribute it and/or modify it
   under the terms of the GNU General Public License as published by the
   Free Software Foundation; either version 2, or (at your option) any
   later version.

   This library is distributed in the hope that it will be useful,
   but WITHOUT ANY WARRANTY; without even the implied warranty of
   MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
   GNU General Public License for more details.

   You should have received a copy of the GNU General Public License
   along with this library; see the file COPYING. If not, write to the
   Free Software Foundation, 51 Franklin Street, Fifth Floor, Boston,
   MA 02110-1301, USA.

   As a special exception, if you link this library with other files,
   some of which are compiled with SDCC, to produce an executable,
   this library does not by itself cause the resulting executable to
   be covered by the GNU General Public License. This exception does
   not however invalidate any other reasons why the executable file
   might be covered by the GNU General Public License.
-------------------------------------------------------------------------*/

#include <string.h>
#include <motodisk.h>

/* Track 20 contains the FAT (sector 2) and the directory (sectors 3 to 16).
   A block has 8 sectors, only 255 bytes of each sector are used. */
#define BLOCKS 160
#define END    0xff

unsigned char moto_disk_drive;
unsigned char moto_disk_error;

/* Byte n + 1 belongs to block n: number of the next block, or 0xc0 + number
   of sectors in the last block */
static unsigned char fat[256];
static unsigned char data[256];

static unsigned char drive, block, sector;
static unsigned int last;               /* bytes in the last sector */
static unsigned int position, available; /* in data */

unsigned char
moto_open (const char *name)
{
  char wanted[11];
  unsigned char i, s;
  unsigned char *entry;

  for (i = 0; i < 11; i++)
    {
      char c = ' ';
      if (*name && (*name != '.' || i >= 8))
        {
          if (i == 8 && *name == '.')
            name++;
          if (*name)
            c = *name++;
        }
      if (c >= 'a' && c <= 'z')
        c -= 'a' - 'A';
      wanted[i] = c;
    }

  block = END;
  sector = 0;
  available = 0;
  drive = moto_disk_drive;

  for (s = 3; s <= 16; s++)
    {
      if ((moto_disk_error = moto_disk_sector (drive, 20, s, data)))
        return moto_disk_error;
      entry = data;
      for (i = 0; i < 8; i++)
        {
          if (*entry == 0xff)
            return moto_disk_error = MOTO_DISK_NOT_FOUND;
          if (!memcmp (entry, wanted, 11))
            {
              last = (unsigned int) entry[14] << 8 | entry[15];
              block = entry[13];
              if (block >= BLOCKS || last > 256)
                {
                  block = END;
                  return moto_disk_error = MOTO_DISK_DAMAGED;
                }
              if ((moto_disk_error = moto_disk_sector (drive, 20, 2, fat)))
                block = END;
              return moto_disk_error;
            }
          entry += 32;
        }
    }
  return moto_disk_error = MOTO_DISK_NOT_FOUND;
}

/* Read the next sector of the file, return the number of bytes. */
static unsigned int
next (unsigned char *buffer)
{
  unsigned char n;
  unsigned int size = 255;

  if (block == END)
    return 0;
  n = fat[block + 1];
  if (n >= BLOCKS && (n < 0xc1 || n > 0xc8))
    {
      block = END;
      moto_disk_error = MOTO_DISK_DAMAGED;
      return 0;
    }
  moto_disk_error = moto_disk_sector (drive, block >> 1, (block & 1 ? 9 : 1) + sector, buffer);
  if (moto_disk_error)
    {
      block = END;
      return 0;
    }
  sector++;
  if (n >= BLOCKS)
    {
      if (sector == (n & 0x0f))
        {
          size = last;
          block = END;
        }
    }
  else if (sector == 8)
    {
      block = n;
      sector = 0;
    }
  return size;
}

unsigned int
moto_read (void *buffer, unsigned int count)
{
  unsigned char *p = buffer;
  unsigned int n;

  while (count)
    {
      if (!available && count >= 256)
        {
          /* directly, as there is space for a complete sector */
          if (!(n = next (p)))
            break;
        }
      else
        {
          if (!available)
            {
              position = 0;
              if (!(available = next (data)))
                break;
            }
          n = available < count ? available : count;
          memcpy (p, data + position, n);
          position += n;
          available -= n;
        }
      p += n;
      count -= n;
    }
  return p - (unsigned char *) buffer;
}

unsigned int
moto_load (const char *name, void *buffer, unsigned int size)
{
  unsigned int n;

  if (moto_open (name))
    return 0;
  n = moto_read (buffer, size);
  return moto_disk_error ? 0 : n;
}
