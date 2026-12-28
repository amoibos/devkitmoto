;--------------------------------------------------------------------------
;  bankmove.s - copy from or to a RAM bank of the TO7/70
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

; The bank is selected by the bits 3 - 7 of port B of the system PIA that are
; low. The usual way, also described in the source code of MAME: the data is 0,
; and the direction register makes these bits outputs, the others stay high.
; Bits 0 - 2 belong to the keyboard, on the TO9 to the printer.
;	0x08: bank 0 (stack), 0x10: bank 1, 0xe0, 0x60, 0xa0, 0x20: banks 2 - 5
PORTB	.equ	0xe7c9	; data or direction
CRB	.equ	0xe7cb	; bit 2: 1: data, 0: direction
	.area	DATA

_moto_bank_code::	.ds	1
_moto_bank_from::	.ds	2
_moto_bank_to::		.ds	2
_moto_bank_bytes::	.ds	2
blocks:	.ds	1
rest:	.ds	1
control:	.ds	1
data:	.ds	1
direction:	.ds	1
	.area	CODE

; First address after the program and its data -> x
_moto_program_end::
	ldx	#s_INITIALIZED
	ldd	#l_INITIALIZED
	leax	d,x
	rts

; Copy 1 to 256 bytes while the bank is visible at 0xa000. The stack is in the
; bank that is replaced: do not use it in between, and disable the interrupts.
_moto_bank_move::
	pshs	cc,y,u
	ldd	_moto_bank_bytes
	andb	#7
	stb	rest
	ldd	_moto_bank_bytes
	lsra
	rorb
	lsra
	rorb
	lsra
	rorb
	stb	blocks
	ldx	_moto_bank_from
	ldu	_moto_bank_to
	orcc	#0x50
	lda	CRB
	sta	control
	ora	#0x04
	sta	CRB
	ldb	PORTB
	stb	data
	anda	#0xfb
	sta	CRB
	ldb	PORTB
	stb	direction
	andb	data		; inputs return the pin instead of the data: assume 0
	stb	data
	andb	#0x07
	ora	#0x04
	sta	CRB
	stb	PORTB
	anda	#0xfb
	sta	CRB
	ldb	direction
	andb	#0x07
	orb	_moto_bank_code
	stb	PORTB
	tst	blocks
	beq	00002$
00001$:
	ldd	,x
	std	,u
	ldd	2,x
	std	2,u
	ldd	4,x
	std	4,u
	ldd	6,x
	std	6,u
	leax	8,x
	leau	8,u
	dec	blocks
	bne	00001$
00002$:
	tst	rest
	beq	00004$
00003$:
	lda	,x+
	sta	,u+
	dec	rest
	bne	00003$
00004$:
; Theodore only knows the values listed above, but the old ones can be
; different: select bank 0 first.
	ldb	direction
	andb	#0x07
	orb	#0x08
	stb	PORTB
	ldb	direction
	stb	PORTB
	lda	control
	ora	#0x04
	sta	CRB
	ldb	data
	stb	PORTB
	lda	control
	sta	CRB
	puls	cc,y,u,pc
