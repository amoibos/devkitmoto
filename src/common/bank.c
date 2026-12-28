/*-------------------------------------------------------------------------
   bank.c - copy from and to additional RAM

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

#include <motobank.h>

#ifdef __MOTO_MO5

unsigned char
moto_bank_count (void)
{
  return 0;
}

unsigned char
moto_bank_write (unsigned char bank, unsigned int offset, const void *from, unsigned int count)
{
  (void) bank; (void) offset; (void) from; (void) count;
  return 0;
}

unsigned char
moto_bank_read (unsigned char bank, unsigned int offset, void *to, unsigned int count)
{
  (void) bank; (void) offset; (void) to; (void) count;
  return 0;
}

unsigned char
moto_screen_store (unsigned char bank)
{
  (void) bank;
  return 0;
}

unsigned char
moto_screen_load (unsigned char bank)
{
  (void) bank;
  return 0;
}

#else

#define WINDOW 0xa000   /* The banks are visible here, usually the one with the stack. */
#define SCREEN ((unsigned char *) 0x4000)
#define PRC    (*(volatile unsigned char *) 0xe7c3)     /* bit 0: pixels or attributes */

#ifdef __MOTO_TO8
/* Pages 0 - 3: screen, program, stack, second screen */
#define MAX 28
#define CODE(bank) ((bank) + 4)
#else
/* Direction register, see bankmove.s. Two banks, four more with the 64 KB extension */
static const unsigned char codes[] = { 0x10, 0xe0, 0x60, 0xa0, 0x20 };
#define MAX 5
#define CODE(bank) codes[bank]
#endif

/* bankmove.s: copy 1 to 256 bytes while a bank is visible */
extern unsigned char moto_bank_code;
extern const unsigned char *moto_bank_from;
extern unsigned char *moto_bank_to;
extern unsigned int moto_bank_bytes;
void moto_bank_move (void);
/* first address after the program and its data */
unsigned int moto_program_end (void);

static unsigned char known, number;

static unsigned char value;

static void
peek (unsigned char bank)
{
  moto_bank_code = CODE (bank);
  moto_bank_from = (unsigned char *) WINDOW;
  moto_bank_to = &value;
  moto_bank_bytes = 1;
  moto_bank_move ();
}

static void
poke (unsigned char bank, unsigned char v)
{
  value = v;
  moto_bank_code = CODE (bank);
  moto_bank_from = &value;
  moto_bank_to = (unsigned char *) WINDOW;
  moto_bank_bytes = 1;
  moto_bank_move ();
}

#ifdef __MOTO_TO8

/* There are 256 or 512 KB. Do not write to other pages than 4 and 20 to find
   out: without the second half, 17 can be the same as 1, i.e. the program. */
static unsigned char
detect (void)
{
  unsigned char low, high, n;

  peek (16);
  high = value;
  poke (16, 0xa5);
  peek (0);
  low = value;
  poke (0, 0x5a);
  peek (16);
  n = value == 0xa5 ? MAX : 12;
  poke (0, low);
  poke (16, high);
  return n;
}

#else

/* Mark the first byte of each bank. A bank that does not exist can be the
   same memory as a lower one, which is marked later. */
static unsigned char
detect (void)
{
  static unsigned char saved[MAX];
  volatile unsigned char *own = (unsigned char *) WINDOW;
  unsigned char i, n, first;

  for (i = MAX; i--; )
    {
      peek (i);
      saved[i] = value;
      poke (i, i ^ 0xa5);
    }
  first = *own;
  *own = 0x5a;
  for (n = 0; n < MAX; n++)
    {
      peek (n);
      if (value != (n ^ 0xa5))
        break;
    }
  *own = first;
  for (i = 0; i < MAX; i++)
    poke (i, saved[i]);
  return n;
}

#endif

unsigned char
moto_bank_count (void)
{
  if (!known)
    {
      known = 1;
      number = moto_program_end () > WINDOW ? 0 : detect ();
    }
  return number;
}

static unsigned char
valid (unsigned char bank, unsigned int offset, unsigned int address, unsigned int count)
{
  return bank < moto_bank_count () && offset <= MOTO_BANK_SIZE && count <= MOTO_BANK_SIZE - offset
    && (address >= WINDOW + MOTO_BANK_SIZE || (address <= WINDOW && count <= WINDOW - address));
}

/* Interrupts are disabled while copying, so do not copy everything at once. */
static void
move (unsigned char bank, const unsigned char *from, unsigned char *to, unsigned int count)
{
  while (count)
    {
      unsigned int n = count > 256 ? 256 : count;
      moto_bank_code = CODE (bank);
      moto_bank_from = from;
      moto_bank_to = to;
      moto_bank_bytes = n;
      moto_bank_move ();
      from += n;
      to += n;
      count -= n;
    }
}

unsigned char
moto_bank_write (unsigned char bank, unsigned int offset, const void *from, unsigned int count)
{
  if (!valid (bank, offset, (unsigned int) from, count))
    return 0;
  move (bank, from, (unsigned char *) WINDOW + offset, count);
  return 1;
}

unsigned char
moto_bank_read (unsigned char bank, unsigned int offset, void *to, unsigned int count)
{
  if (!valid (bank, offset, (unsigned int) to, count))
    return 0;
  move (bank, (unsigned char *) WINDOW + offset, to, count);
  return 1;
}

unsigned char
moto_screen_store (unsigned char bank)
{
  PRC |= 0x01;
  if (!moto_bank_write (bank, 0, SCREEN, 8000))
    return 0;
  PRC &= 0xfe;
  moto_bank_write (bank, 0x2000, SCREEN, 8000);
  PRC |= 0x01;
  return 1;
}

unsigned char
moto_screen_load (unsigned char bank)
{
  PRC |= 0x01;
  if (!moto_bank_read (bank, 0, SCREEN, 8000))
    return 0;
  PRC &= 0xfe;
  moto_bank_read (bank, 0x2000, SCREEN, 8000);
  PRC |= 0x01;
  return 1;
}

#endif
