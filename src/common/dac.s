;--------------------------------------------------------------------------
;  dac.s - sound using the 6 bit DAC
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

; The DAC is port B of the PIA of the joysticks (JOYFIRE), bits 0 - 5. Bits 6
; and 7 remain inputs, so the joysticks can still be used.

	.area	DATA

active:	.ds	1
control:	.ds	1
direction:	.ds	1
muted:	.ds	1

	.area	CODE

	.globl	_moto_dac_on
	.globl	_moto_dac_off
	.globl	_moto_dac
	.globl	_moto_sample
	.globl	_moto_tones

; -> b: 1, or 0 without the PIA
_moto_dac_on::
	ldb	active
	bne	00002$
	lda	JOYCB
	anda	#0x3f
	sta	control
	anda	#0xfb
	bsr	set_control
	bne	00001$
	lda	JOYFIRE
	sta	direction
	ora	#0x3f
	sta	JOYFIRE
	lda	control
	ora	#0x04
	bsr	set_control
	bne	00001$
	clr	JOYFIRE
	UNMUTE			; -> a
	sta	muted
	ldb	#1
	stb	active
00002$:
	rts
00001$:
	clrb
	rts

; The register can be read back if there is a PIA. -> zero flag
set_control:
	sta	JOYCB
	ldb	JOYCB
	andb	#0x3f
	pshs	b
	cmpa	,s+
	rts

_moto_dac_off::
	tst	active
	beq	00001$
	clr	active
	lda	control
	anda	#0xfb
	sta	JOYCB
	lda	direction
	sta	JOYFIRE
	lda	control
	sta	JOYCB
	lda	muted
	MUTE
00001$:
	rts

; b: 0 - 63
_moto_dac::
	tst	active
	beq	00001$
	stb	JOYFIRE
00001$:
	rts

; x: samples, stack: count, delay. 23 + 5 * delay cycles for each sample
_moto_sample::
	pshs	cc,y
	tst	active
	beq	00003$
	ldy	5,s
	beq	00003$
	UNMUTE			; again: the key click of the TO7/70 inverts the bit
	orcc	#0x50
	lda	7,s
	pshs	a
00001$:
	lda	,x+		; 6
	sta	JOYFIRE		; 5
	ldb	,s		; 4
00002$:
	decb			; 2
	bne	00002$		; 3
	leay	-1,y		; 5
	bne	00001$		; 3
	leas	1,s
00003$:
	puls	cc,y,pc

; x: step of voice 1, stack: steps of the voices 2 and 3, milliseconds.
; Each voice is a square wave: the highest bit of a sum that grows by the step
; every 125 cycles. The levels 0 or 21 are added.
_moto_tones::
	pshs	cc,y,u
	tst	active
	lbeq	00003$
	UNMUTE
	ldd	11,s		; 8 loops are 1 ms
	aslb
	rola
	aslb
	rola
	aslb
	rola
	std	,--s
	beq	00002$
	ldy	,s
	ldu	11,s
	ldd	9,s
	pshs	d,u		; 9,s: step 2, 11,s: step 3
	pshs	x		; 7,s: step 1
	ldd	#0
	pshs	d		; 5,s: sum 3
	pshs	d		; 3,s
	pshs	d		; 1,s
	pshs	a		; ,s: level
	orcc	#0x50
00001$:
	ldd	1,s		; 6
	addd	7,s		; 7
	std	1,s		; 6
	lsla			; 2
	lda	#0		; 2
	sbca	#0		; 2
	anda	#21		; 2
	sta	,s		; 4
	ldd	3,s		; 6
	addd	9,s		; 7
	std	3,s		; 6
	lsla			; 2
	lda	#0		; 2
	sbca	#0		; 2
	anda	#21		; 2
	adda	,s		; 4
	sta	,s		; 4
	ldd	5,s		; 6
	addd	11,s		; 7
	std	5,s		; 6
	lsla			; 2
	lda	#0		; 2
	sbca	#0		; 2
	anda	#21		; 2
	adda	,s		; 4
	sta	JOYFIRE		; 5
	mul			; 11
	nop			; 2
	nop			; 2
	leay	-1,y		; 5
	bne	00001$		; 3
	leas	13,s
00002$:
	leas	2,s
00003$:
	puls	cc,y,u,pc
