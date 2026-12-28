/*-------------------------------------------------------------------------
   moto.h - functions for Thomson MO and TO computers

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

#ifndef __MOTO_H
#define __MOTO_H 1

/* Characters with a special meaning for putchar () */
#define MOTO_CHAR_LEFT    0x08
#define MOTO_CHAR_DOWN    0x0a
#define MOTO_CHAR_CLS     0x0c /* Clear screen */
#define MOTO_CHAR_CURSOR_ON  0x11
#define MOTO_CHAR_CURSOR_OFF 0x14

/* Read the keyboard. Returns 0 if no key is pressed. */
unsigned char moto_getkey (void);

/* Keys returned by moto_getkey () */
#define MOTO_KEY_LEFT     0x08
#define MOTO_KEY_RIGHT    0x09
#define MOTO_KEY_DOWN     0x0a
#define MOTO_KEY_UP       0x0b

/* Read joystick 0 or 1. Returns the bits that are active, 0 without joysticks. */
#define MOTO_JOY_UP       0x01
#define MOTO_JOY_DOWN     0x02
#define MOTO_JOY_LEFT     0x04
#define MOTO_JOY_RIGHT    0x08
#define MOTO_JOY_FIRE     0x10
unsigned char moto_joystick (unsigned char number);

/* Light pen. moto_pen returns 1 and the position (x: 0 to 319, y: 0 to 199) if
   the pen sees the screen, otherwise 0. It only sees bright colors, and waits
   for the picture: this takes up to two frames.
   moto_pen_button returns 1 while the pen is pressed or its button is. */
unsigned char moto_pen (unsigned int *x, unsigned char *y);
unsigned char moto_pen_button (void);

/* Mouse: MO6, PC128, TO8, TO8D and TO9+. It uses the connector of the
   joysticks: do not call moto_joystick meanwhile.
   moto_mouse_on returns 1, or 0 if the computer does not support a mouse. It
   cannot find out if one is connected. Call moto_mouse_off before the end. */
unsigned char moto_mouse_on (void);
void moto_mouse_off (void);
/* Returns 1 and the position (x: 0 to 319, y: 0 to 199), or 0 without a mouse. */
unsigned char moto_mouse (unsigned int *x, unsigned char *y);
/* Bit 0: first button, bit 1: second button */
unsigned char moto_mouse_buttons (void);

/* Short beep */
void moto_beep (void);

#endif
