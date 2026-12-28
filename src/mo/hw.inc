;--------------------------------------------------------------------------
;  hw.inc - hardware addresses of Thomson MO computers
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

VRAM	.equ	0x0000	; screen, 200 lines of 40 bytes
PRC	.equ	0xa7c0	; bit 0: video memory bank, bits 1 - 4: border color (only MO5)
SYS2	.equ	0xa7dd	; MO6, PC128: bits 0 - 3: border color, 4 - 5: ROM, 6 - 7: page
SYS2R	.equ	0xa7e4	; MO6, PC128: bits 4 - 7 of SYS2
MODEL	.equ	0xfff0	; 0: MO5, 1: MO6, PC128
VSYNC	.equ	0xa7e7	; bit 7: 0 during the vertical blanking
JOYDIR	.equ	0xa7cc	; 0: pressed. Bits 0 - 3: up, down, left, right, 4 - 7: second joystick
JOYFIRE	.equ	0xa7cd	; 0: pressed. Bit 6: button, 7: button of the second joystick
JOYCA	.equ	0xa7ce	; bit 2: JOYDIR is 1: data, 0: direction
JOYCB	.equ	0xa7cf	; bit 2: the same for JOYFIRE
MONITOR	.equ	0x2000	; variables of the monitor
DKROM	.equ	0xa000	; ROM of the disk controller
DKCO	.equ	0xa004	; its entry, sets dp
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
; Mouse. The monitor of the MO5 does not support it.
MOUSEFLAG	.equ	0x2079
MOUSEX	.equ	0x207a
MOUSEY	.equ	0x207c
	.macro	MOUSEMODEL
	lda	MODEL
	cmpa	#1
	.endm
	.macro	GETMOUSE
	swi
	.db	0x40
	.endm
	.macro	GETBUTTONS
	swi
	.db	0x3e
	.endm
; Sound is off if bit 2 of port A is set on the MO6. On the MO5, this is the border.
	.macro	UNMUTE
	lda	MODEL
	anda	#0x01
	lsla
	lsla
	anda	0xa7c0		; 0 on the MO5
	tfr	a,b
	comb
	andb	0xa7c0
	stb	0xa7c0
	.endm
	.macro	MUTE		; a: result of UNMUTE
	ora	0xa7c0
	sta	0xa7c0
	.endm
