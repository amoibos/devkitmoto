/*-------------------------------------------------------------------------
  motobin.c - convert Intel Hex files to the file formats of Thomson computers

  This program is free software; you can redistribute it and/or modify it
  under the terms of the GNU General Public License as published by the
  Free Software Foundation; either version 2, or (at your option) any
  later version.

  This program is distributed in the hope that it will be useful,
  but WITHOUT ANY WARRANTY; without even the implied warranty of
  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
  GNU General Public License for more details.

  You should have received a copy of the GNU General Public License
  along with this program; if not, write to the Free Software
  Foundation, 59 Temple Place - Suite 330, Boston, MA 02111-1307, USA.
-------------------------------------------------------------------------*/

#include <ctype.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef unsigned char BYTE;

static BYTE mem[0x10000];
static bool used[0x10000];

/* At most 0x8000 parts with 5 bytes of header, plus the end marker. */
static BYTE bin[0x10000 + 5 * 0x8000 + 5];

static void
die (const char *msg, const char *arg)
{
  fprintf (stderr, "motobin: %s%s%s\n", msg, arg ? ": " : "", arg ? arg : "");
  exit (1);
}

static void
usage (void)
{
  fprintf (stderr,
           "Usage: motobin [options] input.ihx output\n"
           "The format depends on the extension of the output file:\n"
           "  .k7       cassette\n"
           "  .bin      binary file as used by LOADM\n"
           "  .rom      MEMO7 cartridge that copies the program into the RAM (only TO)\n"
           "Options:\n"
           "  -m mo|to  family of the computer (default: mo)\n"
           "  -n name   name on the cassette or cartridge, up to 8 characters (default: PROGRAM)\n"
           "  -e addr   execution address (default: lowest used address)\n");
  exit (1);
}

static void
read_ihx (const char *name)
{
  FILE *f = fopen (name, "r");
  char line[600];
  bool end = false;

  if (!f)
    die ("can't open input file", name);

  while (!end && fgets (line, sizeof (line), f))
    {
      BYTE rec[256 + 5];
      BYTE sum = 0;
      int n = 0;

      line[strcspn (line, "\r\n")] = 0;
      if (!line[0])
        continue;
      if (line[0] != ':')
        die ("not an Intel Hex file", name);
      for (const char *p = line + 1; *p; p += 2)
        {
          unsigned int b;
          if (!isxdigit ((BYTE) p[0]) || !isxdigit ((BYTE) p[1]) || n >= (int) sizeof (rec))
            die ("invalid record", line);
          sscanf (p, "%2x", &b);
          rec[n++] = b;
          sum += b;
        }
      if (n < 5 || n != rec[0] + 5 || sum)
        die ("invalid record", line);

      switch (rec[3])
        {
        case 0:
          for (int i = 0, a = rec[1] << 8 | rec[2]; i < rec[0]; i++, a++)
            {
              if (a > 0xffff)
                die ("address out of range", line);
              if (used[a])
                die ("overlapping data", line);
              mem[a] = rec[4 + i];
              used[a] = true;
            }
          break;
        case 1:
          end = true;
          break;
        default:
          die ("unsupported record type", line);
        }
    }

  if (!end)
    die ("unexpected end of file", name);
  fclose (f);
}

/* The format used by LOADM:
 * For each contiguous part: 0x00, 16-bit size, 16-bit address, data
 * At the end: 0xff, 0x0000, 16-bit execution address
 */
static int
make_bin (long exec)
{
  int n = 0;

  for (int start = 0; start < 0x10000;)
    {
      int end;
      if (!used[start])
        {
          start++;
          continue;
        }
      /* The size has to fit into 16 bits. */
      for (end = start; end < 0x10000 && end - start < 0xffff && used[end]; end++)
        ;
      if (exec < 0)
        exec = start;
      bin[n++] = 0x00;
      bin[n++] = (end - start) >> 8;
      bin[n++] = (end - start) & 0xff;
      bin[n++] = start >> 8;
      bin[n++] = start & 0xff;
      memcpy (bin + n, mem + start, end - start);
      n += end - start;
      start = end;
    }

  if (!n)
    die ("the input file is empty", NULL);
  bin[n++] = 0xff;
  bin[n++] = 0x00;
  bin[n++] = 0x00;
  bin[n++] = exec >> 8;
  bin[n++] = exec & 0xff;

  return n;
}

/* A block on a cassette:
 * MO: leader, 0x3c5a, type, size, data, checksum
 * TO: leader, 0x013c, type, size, data, checksum
 */
static void
k7_block (FILE *f, bool to, BYTE type, const BYTE *data, int len)
{
  BYTE sum = 0;

  if (to)
    {
      for (int i = 0; i < 16; i++)
        putc (0xff, f);
      putc (0x01, f);
      putc (0x3c, f);
      putc (type, f);
      putc (len, f);            /* only the data */
      sum = type + len;
      for (int i = 0; i < len; i++)
        {
          putc (data[i], f);
          sum += data[i];
        }
      putc (sum, f);
      return;
    }

  for (int i = 0; i < 16; i++)
    putc (0x01, f);
  putc (0x3c, f);
  putc (0x5a, f);
  putc (type, f);
  putc ((len + 2) & 0xff, f);   /* includes size and checksum, 0 means 256 */
  for (int i = 0; i < len; i++)
    {
      putc (data[i], f);
      sum += data[i];
    }
  putc (-sum & 0xff, f);
}

static void
write_k7 (FILE *f, bool to, int size, const char *name)
{
  BYTE header[20] = { 0 };
  const int max = to ? 128 : 254;

  memset (header, ' ', 8);
  for (int i = 0; name[i]; i++)
    header[i] = toupper ((BYTE) name[i]);
  memcpy (header + 8, "BIN", 3);
  header[11] = 0x02;            /* machine code */
  header[12] = 0x00;            /* binary */
  header[13] = to ? 0xff : 0x00;

  k7_block (f, to, 0x00, header, to ? 20 : 14);
  for (int i = 0; i < size; i += max)
    k7_block (f, to, 0x01, bin + i, size - i < max ? size - i : max);
  k7_block (f, to, 0xff, NULL, 0);
}

/* A MEMO7 cartridge, visible at 0x0000 - 0x3fff:
 * 0x00  name for the menu: 0x20, name, 0x04
 * 0x1a  checksum of the bytes before it
 * 0x1c  warm start address, cold start address
 * 0x20  0xa55a
 * 0x22  loader, followed by the program in the format of LOADM
 */
static void
write_rom (FILE *f, int size, const char *name)
{
  static const BYTE loader[] = {
    0x10, 0xce, 0xe0, 0x00,     /*       lds #0xe000    end of the RAM */
    0x8e, 0x00, 0x49,           /*       ldx #0x0049    program */
    0xa6, 0x80,                 /* part: lda ,x+ */
    0x26, 0x0f,                 /*       bne run */
    0x10, 0xae, 0x81,           /*       ldy ,x++       size */
    0xee, 0x81,                 /*       ldu ,x++       address */
    0xa6, 0x80,                 /* copy: lda ,x+ */
    0xa7, 0xc0,                 /*       sta ,u+ */
    0x31, 0x3f,                 /*       leay -1,y */
    0x26, 0xf8,                 /*       bne copy */
    0x20, 0xed,                 /*       bra part */
    0xad, 0x98, 0x02,           /* run:  jsr [2,x]      execution address */
    0xbd, 0xe8, 0x06,           /* wait: jsr 0xe806     GETC: keep the output visible */
    0x5d,                       /*       tstb */
    0x27, 0xfa,                 /*       beq wait */
    0x6e, 0x9f, 0xff, 0xfe      /*       jmp [0xfffe]   reset */
  };
  static BYTE rom[0x4000];
  const int start = 0x22 + sizeof (loader);
  int n = 0;

  if (size > (int) sizeof (rom) - start)
    die ("the program is too large for a cartridge", NULL);

  rom[n++] = 0x20;
  while (*name)
    rom[n++] = toupper ((BYTE) *name++);
  rom[n] = 0x04;
  rom[0x1a] = 0x55;
  for (int i = 0; i < 0x1a; i++)
    rom[0x1a] += rom[i];
  rom[0x1d] = rom[0x1f] = 0x22;
  rom[0x20] = 0xa5;
  rom[0x21] = 0x5a;
  memcpy (rom + 0x22, loader, sizeof (loader));
  memcpy (rom + start, bin, size);
  fwrite (rom, 1, sizeof (rom), f);
}

int
main (int argc, char **argv)
{
  const char *name = "PROGRAM", *ext;
  long exec = -1;
  int i, size;
  bool to = false;
  enum { K7, BIN, ROM } format;
  FILE *f;

  for (i = 1; i < argc && argv[i][0] == '-'; i += 2)
    {
      char *e;

      if (i + 1 >= argc)
        usage ();
      if (!strcmp (argv[i], "-n"))
        {
          name = argv[i + 1];
          if (!name[0] || strlen (name) > 8)
            die ("the file name needs 1 to 8 characters", name);
        }
      else if (!strcmp (argv[i], "-m"))
        {
          if (strcmp (argv[i + 1], "mo") && strcmp (argv[i + 1], "to"))
            die ("unknown family", argv[i + 1]);
          to = argv[i + 1][0] == 't';
        }
      else if (!strcmp (argv[i], "-e"))
        {
          exec = strtol (argv[i + 1], &e, 0);
          if (*e || e == argv[i + 1] || exec < 0 || exec > 0xffff)
            die ("invalid address", argv[i + 1]);
        }
      else
        usage ();
    }
  if (argc - i != 2)
    usage ();

  ext = strrchr (argv[i + 1], '.');
  if (ext && !strcmp (ext, ".k7"))
    format = K7;
  else if (ext && !strcmp (ext, ".bin"))
    format = BIN;
  else if (ext && !strcmp (ext, ".rom") && to)
    format = ROM;
  else
    die ("unknown output format", argv[i + 1]);

  read_ihx (argv[i]);
  size = make_bin (exec);

  if (!(f = fopen (argv[i + 1], "wb")))
    die ("can't create output file", argv[i + 1]);
  if (format == K7)
    write_k7 (f, to, size, name);
  else if (format == ROM)
    write_rom (f, size, name);
  else
    fwrite (bin, 1, size, f);
  if (ferror (f) | fclose (f))
    die ("can't write output file", argv[i + 1]);

  return 0;
}
