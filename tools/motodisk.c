/*-------------------------------------------------------------------------
   motodisk.c - create floppy disk images for Thomson MO and TO computers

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
-------------------------------------------------------------------------*/

/* Tracks have 16 sectors of 256 bytes. The image contains all sectors of the
 * first side, then those of the second one. Each side is a separate disk with
 * its own directory for the computer.
 *
 * Track 20: sector 1: name of the disk, 2: FAT, 3 - 16: directory
 * FAT: byte n + 1 belongs to block n (8 sectors): 0xff: free, 0xfe: reserved,
 *   number of the next block, or 0xc0 + number of sectors in the last block.
 * Files only use 255 bytes of each sector.
 */

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef unsigned char BYTE;

#define SIDE     (80 * 16 * 256)
#define BLOCKS   160
#define ENTRIES  (14 * 256 / 32)

static BYTE image[2 * SIDE];

static void
die (const char *msg, const char *arg)
{
  fprintf (stderr, "motodisk: %s%s%s\n", msg, arg ? ": " : "", arg ? arg : "");
  exit (1);
}

static void
usage (void)
{
  fprintf (stderr,
           "Usage: motodisk output.fd [name=]file ... [-1 [name=]file ...]\n"
           "Creates a disk of 80 tracks and 320 KB per side containing the files.\n"
           "  name      name on the disk, up to 8.3 characters (default: name of the file)\n"
           "  -1        the following files are on the second side (drive 1)\n");
  exit (1);
}

static void
format (BYTE *side)
{
  BYTE *t = side + 20 * 16 * 256;

  memset (side, 0xe5, SIDE);
  memset (t, 0xff, 16 * 256);
  memset (t, ' ', 8);
  t[256] = 0;
  t[256 + 41] = t[256 + 42] = 0xfe;     /* track 20 */
  memset (t + 256 + BLOCKS + 1, 0xfe, 256 - BLOCKS - 1);
}

static void
convert_name (BYTE *entry, const char *name)
{
  const char *dot = strrchr (name, '.');
  size_t n = dot ? (size_t) (dot - name) : strlen (name), e = dot ? strlen (dot + 1) : 0;

  if (n < 1 || n > 8 || e > 3 || (dot && memchr (name, '.', n)))
    die ("the name needs 1 to 8 characters and an extension of up to 3", name);
  memset (entry, ' ', 11);
  for (size_t i = 0; i < n; i++)
    entry[i] = toupper ((BYTE) name[i]);
  for (size_t i = 0; i < e; i++)
    entry[8 + i] = toupper ((BYTE) dot[1 + i]);
  for (int i = 0; i < 11; i++)
    if (entry[i] < ' ' || entry[i] > '~' || strchr ("\"():*?/\\", entry[i]))
      die ("invalid character in the name", name);
}

static void
add (BYTE *side, char *arg)
{
  BYTE *t = side + 20 * 16 * 256, *fat = t + 256 + 1, *entry = t + 2 * 256;
  BYTE name[11];
  char *path = strchr (arg, '='), *base = arg;
  int block = -1, sector = 8, size = 0, i;
  FILE *f;

  if (path)
    *path++ = 0;
  else
    {
      path = arg;
      for (char *p = arg; *p; p++)
        if (*p == '/' || *p == '\\')
          base = p + 1;
    }
  convert_name (name, base);
  for (i = 0; i < ENTRIES && entry[0] != 0xff; i++, entry += 32)
    if (!memcmp (entry, name, 11))
      die ("two files have the same name", base);
  if (i == ENTRIES)
    die ("the directory is full", base);

  if (!(f = fopen (path, "rb")))
    die ("can't open input file", path);
  memset (entry, 0, 32);
  memcpy (entry, name, 11);
  entry[11] = memcmp (name + 8, "BAS", 3) ? 2 : 0;      /* 2: machine code, 0: BASIC */

  /* An empty file has one sector, too. */
  for (int c = fgetc (f), first = 1; first || c != EOF; first = 0)
    {
      BYTE *p;

      if (sector == 8)
        {
          int n = block < 0 ? 0 : block + 1;
          while (n < BLOCKS && fat[n] != 0xff)
            n++;
          if (n == BLOCKS)
            die ("the disk is full", path);
          if (block < 0)
            entry[13] = n;
          else
            fat[block] = n;
          block = n;
          sector = 0;
        }
      p = side + (block * 8 + sector++) * 256;
      for (size = 0; size < 255 && c != EOF; size++, c = fgetc (f))
        p[size] = c;
      fat[block] = 0xc0 + sector;
    }
  entry[14] = 0;
  entry[15] = size;
  if (ferror (f))
    die ("can't read input file", path);
  fclose (f);
}

int
main (int argc, char **argv)
{
  int sides = 1;
  FILE *f;

  if (argc < 3 || argv[1][0] == '-')
    usage ();
  format (image);
  format (image + SIDE);
  for (int i = 2; i < argc; i++)
    if (!strcmp (argv[i], "-1"))
      sides = 2;
    else if (argv[i][0] == '-')
      usage ();
    else
      add (image + (sides - 1) * SIDE, argv[i]);

  if (!(f = fopen (argv[1], "wb")))
    die ("can't create output file", argv[1]);
  fwrite (image, 1, sides * SIDE, f);
  if (ferror (f) | fclose (f))
    die ("can't write output file", argv[1]);
  return 0;
}
