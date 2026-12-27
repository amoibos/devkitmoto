;--------------------------------------------------------------------------
;  joystick.s - read the joysticks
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

	.area	CODE

	.globl	_moto_joystick

; b: 0 or 1 -> b: bits 0 - 3: up, down, left, right, bit 4: button
_moto_joystick::
; The control register can be read back if there is a joystick interface.
	lda	#0x04
	sta	JOYCA
	lda	JOYCA
	anda	#0x3f
	cmpa	#0x04
	bne	00003$
	lda	JOYCB
	ora	#0x04
	sta	JOYCB
	tstb
	bne	00001$
	ldb	JOYDIR
	lda	JOYFIRE
	lsla
	bra	00002$
00001$:
	ldb	JOYDIR
	lsrb
	lsrb
	lsrb
	lsrb
	lda	JOYFIRE
00002$:
; a: bit 7 is the button
	comb
	andb	#0x0f
; Opposite directions at the same time are impossible: no interface.
	pshs	d
	lsrb
	andb	1,s
	bitb	#0x05		; up and down, left and right
	puls	d
	bne	00003$
	tsta
	bmi	00004$
	orb	#0x10
00004$:
	rts
00003$:
	clrb
	rts