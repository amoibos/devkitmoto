/*-------------------------------------------------------------------------
   motosnd.h - sound of Thomson MO and TO computers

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

#ifndef __MOTOSND_H
#define __MOTOSND_H 1

/* Sound using the 6 bit DAC. It is part of the extension for games and music on
   the MO5, TO7/70 and TO9, and built into the MO6, PC128, TO8, TO8D and TO9+.
   The functions return when the sound has ended, interrupts are disabled
   meanwhile. Joysticks can be used at the same time, but not the mouse. */

/* Call this first. Returns 0 if there is no DAC, then the other functions do nothing. */
unsigned char moto_dac_on (void);
void moto_dac_off (void);

/* Set the level, 0 to 63 */
void moto_dac (unsigned char level);

/* Play samples, one byte each: 0 to 63 */
void moto_sample (const unsigned char *samples, unsigned int count, unsigned char delay);
/* The delay for a number of samples per second, 1000 to 35000. It is rounded,
   e.g. 8000 results in 8130. */
#define MOTO_SAMPLE_RATE(hz) ((unsigned char) ((1000000L / (hz) - 23) / 5))

/* Play three square waves, up to 8191 ms. 0: no tone */
void moto_tones (unsigned int tone1, unsigned int tone2, unsigned int tone3, unsigned int ms);
/* A tone by its frequency, up to 3000 Hz */
#define MOTO_HZ(hz) ((unsigned int) ((hz) * 1024L / 125))
/* Notes of the octave starting at C4 (262 Hz). For the next octave, use
   MOTO_C * 2, for the one below MOTO_C / 2. */
#define MOTO_C        2143
#define MOTO_C_SHARP  2271
#define MOTO_D        2406
#define MOTO_D_SHARP  2549
#define MOTO_E        2700
#define MOTO_F        2861
#define MOTO_F_SHARP  3031
#define MOTO_G        3211
#define MOTO_G_SHARP  3402
#define MOTO_A        3604 /* 440 Hz */
#define MOTO_A_SHARP  3819
#define MOTO_B        4046

#endif
