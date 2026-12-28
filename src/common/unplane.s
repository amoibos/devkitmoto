;--------------------------------------------------------------------------
;  unplane.s - unpack pictures made by motopic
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

	.globl	_moto_unplane
	.globl	_moto_plane_select

; b: 0: attributes, 1: pixels
_moto_plane_select::
	tstb
	beq	00001$
	PIXELS
	rts
00001$:
	COLORS
	rts

; Unpack the pixels or attributes, see tools/motopic.c for the format.
; x: address on the screen, stack: data, width, height -> x: end of the data
_moto_unplane::
	pshs	y,u
	tfr	x,u
	ldy	6,s
00001$:				; next column
	ldb	9,s
	pshs	u
	pshs	b		; ,s: lines left, 1,s: top of the column
00002$:
	ldb	,y+
	bmi	00004$
	incb
	bsr	count
00003$:
	lda	,y+
	sta	,u
	leau	40,u
	decb
	bne	00003$
	bra	00008$
00004$:
	bitb	#0x40
	bne	00005$
	andb	#0x3f
	addb	#2
	bsr	count
	pshs	b
	ldb	,y		; rows above, columns to the left
	lsrb
	lsrb
	lsrb
	lsrb
	lda	#40
	mul
	pshs	d
	ldb	,y+
	andb	#0x0f
	clra
	addd	,s++
	nega
	negb
	sbca	#0
	leax	d,u
	puls	b
	bra	00006$
00005$:
	andb	#0x3f
	addb	#3
	bsr	count
	ldx	,y++
	pshs	u
	tfr	x,d
	addd	,s++
	tfr	d,x
	ldb	count_b
00006$:
	lda	,x
	leax	40,x
	sta	,u
	leau	40,u
	decb
	bne	00006$
00008$:
	tst	,s
	bne	00002$
	ldu	1,s
	leau	1,u
	leas	3,s
	dec	8,s
	bne	00001$
	tfr	y,x
	puls	y,u,pc

; Subtract b from the lines left.
count:
	stb	count_b
	lda	2,s
	suba	count_b
	sta	2,s
	rts

	.area	DATA
count_b:
	.ds	1
