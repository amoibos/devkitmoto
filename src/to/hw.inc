;--------------------------------------------------------------------------
;  hw.inc - hardware addresses of Thomson TO computers
;
;  This library is free software; you can redistribute it and/or modify it
;  under the terms of the GNU General Public License as published by the
;  Free Software Foundation; either version 2, or (at your option) any
;  later version.
;
;  This library is distributed in the hope that it will be useful,
;  but WITHOUT ANY WARRANTY; without even the implied warranty of
;  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
;  GNU General Public License for more details.
;
;  You should have received a copy of the GNU General Public License
;  along with this library; see the file COPYING. If not, write to the
;  Free Software Foundation, 51 Franklin Street, Fifth Floor, Boston,
;  MA 02110-1301, USA.
;
;  As a special exception, if you link this library with other files,
;  some of which are compiled with SDCC, to produce an executable,
;  this library does not by itself cause the resulting executable to
;  be covered by the GNU General Public License. This exception does
;  not however invalidate any other reasons why the executable file
;  might be covered by the GNU General Public License.
;--------------------------------------------------------------------------

VRAM	.equ	0x4000	; screen, 200 lines of 40 bytes
PRC	.equ	0xe7c3	; bit 0: video memory bank, bits 4 - 6 and 2: border color (only TO7/70)
SYS2	.equ	0xe7dd	; bits 0 - 3: border color, TO8, TO9+: 6 - 7: page
SYS2R	.equ	0xe7e4	; TO8, TO9+: bits 4 - 7 of SYS2
MODEL	.equ	0xfff0	; 0: TO7, 1: TO7/70, 2: TO9, 3: TO8, TO8D, 6: TO9+
VSYNC	.equ	0xe7e7	; bit 7: 0 during the vertical blanking
JOYDIR	.equ	0xe7cc	; 0: pressed. Bits 0 - 3: up, down, left, right, 4 - 7: second joystick
JOYFIRE	.equ	0xe7cd	; 0: pressed. Bit 6: button, 7: button of the second joystick
JOYCA	.equ	0xe7ce	; bit 2: JOYDIR is 1: data, 0: direction
JOYCB	.equ	0xe7cf	; bit 2: the same for JOYFIRE
MONITOR	.equ	0x6000	; variables of the monitor
DKROM	.equ	0xe000	; ROM of the disk controller
DKCO	.equ	0xe82a	; its entry in the monitor, sets dp
; Select the video memory bank at VRAM. Destroys a.
	.macro	PIXELS
	lda	PRC
	ora	#0x01
	sta	PRC
	.endm

	.macro	COLORS
	lda	PRC
	anda	#0xfe
	sta	PRC
	.endm
; Mouse. The monitor of the TO7/70 and TO9 does not support it.
MOUSEFLAG	.equ	0x6074
MOUSEX	.equ	0x60d8
MOUSEY	.equ	0x60d6
	.macro	MOUSEMODEL
	lda	MODEL
	cmpa	#3
	beq	. + 4
	cmpa	#6
	.endm
	.macro	GETMOUSE
	jsr	0xec06
	.endm
	.macro	GETBUTTONS
	jsr	0xec09
	.endm
; Sound is off if bit 3 of the control register of the 6846 is set.
	.macro	UNMUTE
	lda	0xe7c1
	tfr	a,b
	andb	#0xf7
	stb	0xe7c1
	anda	#0x08
	.endm
	.macro	MUTE		; a: result of UNMUTE
	ora	0xe7c1
	sta	0xe7c1
	.endm
