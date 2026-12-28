/*-------------------------------------------------------------------------
   motobank.h - additional RAM of Thomson TO computers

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

#ifndef __MOTOBANK_H
#define __MOTOBANK_H 1

/* Memory that is not used by the program, in banks of 16 KB. Its content is
   copied from and to the memory of the program.

   The program and its data have to end below 0xa000, otherwise there are no
   banks. The MO computers have no banks yet, moto_bank_count returns 0 there. */
#define MOTO_BANK_SIZE 0x4000

/* Number of free banks. They are numbered starting at 0. */
unsigned char moto_bank_count (void);

/* Copy count bytes from or to a bank, inside of one bank. Return 1, or 0 if
   this is not possible. The other address can be static data or the screen,
   but not a local variable, as the stack is not available meanwhile. */
unsigned char moto_bank_write (unsigned char bank, unsigned int offset, const void *from, unsigned int count);
unsigned char moto_bank_read (unsigned char bank, unsigned int offset, void *to, unsigned int count);

/* Copy the pixels (offset 0) and attributes (offset 0x2000) of the screen, 8000
   bytes each, from or to a bank. Return 1, or 0 if there is no such bank. */
unsigned char moto_screen_store (unsigned char bank);
unsigned char moto_screen_load (unsigned char bank);

#endif
