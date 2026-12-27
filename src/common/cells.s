;--------------------------------------------------------------------------
;  cells.s - draw rectangles of bytes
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

	.globl	_moto_blit
	.globl	_moto_fill
	.globl	_moto_paint
	.globl	_moto_attr

; b: column, stack: y, width, height, address of the pixels
_moto_blit::
	pshs	y,u
	pshs	b
	lda	7,s
	bsr	locate
	ldy	10,s
	lda	9,s
	pshs	a
00001$:
	pshs	u
	ldb	11,s
00002$:
	lda	,y+
	sta	,u+
	decb
	bne	00002$
	puls	u
	leau	40,u
	dec	,s
	bne	00001$
	leas	1,s
	bra	paint

; b: column, stack: y, width, height, value
_moto_fill::
	pshs	y,u
	pshs	b
	lda	7,s
	bsr	locate
	lda	10,s
	bsr	block
	bra	paint

; b: column, stack: y, width, height
_moto_paint::
	pshs	y,u
	pshs	b
paint:
	COLORS
	lda	7,s
	ldb	,s
	bsr	locate
	lda	_moto_attr
	bsr	block
	PIXELS
	puls	b
	puls	y,u,pc

; a: y, b: column -> u: address
locate:
	pshs	b
	ldb	#40
	mul
	addd	#VRAM
	addb	,s+
	adca	#0
	tfr	d,u
	rts

; a: value, u: address. Width and height are at 10,s and 11,s.
block:
	ldb	11,s
	pshs	b
00001$:
	pshs	u
	ldb	13,s
00002$:
	sta	,u+
	decb
	bne	00002$
	puls	u
	leau	40,u
	dec	,s
	bne	00001$
	leas	1,s
	rts
