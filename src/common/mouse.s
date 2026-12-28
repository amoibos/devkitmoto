;--------------------------------------------------------------------------
;  mouse.s - mouse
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

	.include	"hw.inc"

	.area	DATA

active:	.ds	1
old:	.ds	1

	.area	CODE

	.globl	_moto_mouse_on
	.globl	_moto_mouse_off
	.globl	_moto_mouse
	.globl	_moto_mouse_buttons

; Bit 6 of MOUSEFLAG: a mouse is connected. The monitor only counts its movement
; if this is set. It is not after starting a TO8 in an emulator.

; -> b: 1 if the monitor supports a mouse
_moto_mouse_on::
	ldb	active
	bne	00002$
	MOUSEMODEL		; -> zero flag
	beq	00001$
	clrb
	rts
00001$:
	pshs	cc
	orcc	#0x50
	lda	MOUSEFLAG
	sta	old
	ora	#0x40
	sta	MOUSEFLAG
	ldd	#160
	std	MOUSEX
	ldd	#100
	std	MOUSEY
	lda	#0x1f		; interrupts for both axes
	sta	JOYCA
	tst	JOYDIR
	puls	cc
	ldb	#1
	stb	active
00002$:
	rts

_moto_mouse_off::
	tst	active
	beq	00001$
	pshs	cc
	orcc	#0x50
	lda	#0x04
	sta	JOYCA
	tst	JOYDIR
	lda	old
	sta	MOUSEFLAG
	clr	active
	puls	cc
00001$:
	rts

; x: address of x, stack: address of y -> b: 1 if there is a position
_moto_mouse::
	pshs	dp,y,u
	ldb	active
	beq	00002$
	pshs	x
	GETMOUSE		; -> x, y, carry: error
	bcs	00001$
	puls	u
	stx	,u
	tfr	y,d
	ldx	7,s
	stb	,x
	ldb	#1
	puls	dp,y,u,pc
00001$:
	leas	2,s
	clrb
00002$:
	puls	dp,y,u,pc

; -> b: bit 0: first button, bit 1: second button
_moto_mouse_buttons::
	pshs	dp,y,u
	ldb	active
	beq	00001$
	GETBUTTONS		; -> carry: first button, zero flag: second button
	tfr	cc,b
	andb	#0x05
	cmpb	#0x04
	blo	00001$
	subb	#0x02
00001$:
	puls	dp,y,u,pc
