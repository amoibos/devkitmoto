;--------------------------------------------------------------------------
;  sprshift.s - shift the pixels of a sprite to its position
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

	.globl	_moto_shift_dst
	.globl	_moto_shift_width
	.globl	_moto_shift_first
	.globl	_moto_shift_full
	.globl	_moto_shift_last
	.globl	_moto_shift_lines
	.globl	_moto_shift_factor
	.globl	_moto_shift_invert

_moto_shift_dst::	.ds	2	; result, every second byte is written
_moto_shift_width::	.ds	1	; bytes per line of the source
_moto_shift_first::	.ds	1	; bytes to skip on the left
_moto_shift_full::	.ds	1	; bytes per line to read
_moto_shift_last::	.ds	1	; not 0: another byte with the rest
_moto_shift_lines::	.ds	1
_moto_shift_factor::	.ds	1	; 128 >> pixels to shift
_moto_shift_invert::	.ds	1	; 0xff to invert the result
rest:	.ds	1
count:	.ds	1

	.area	CODE

	.globl	_moto_sprite_shift
	.globl	_moto_sprite_cover

; Without a mask: keep the background where there are no pixels.
; x: buffer, stack: number of bytes on the screen
_moto_sprite_cover::
	pshs	y
	ldy	4,s
00001$:
	lda	1,x
	coma
	sta	,x++
	leay	-1,y
	bne	00001$
	puls	y,pc

; x: source
_moto_sprite_shift::
	pshs	y,u
	tfr	x,y
	ldu	_moto_shift_dst
line:
	tfr	y,x
	clr	rest
	ldb	_moto_shift_first
	beq	00001$
	decb
	abx
	lda	,x+
	ldb	_moto_shift_factor
	mul
	lslb
	stb	rest
00001$:
	lda	_moto_shift_full
	beq	00003$
	sta	count
00002$:
	lda	,x+
	ldb	_moto_shift_factor
	mul
	lslb
	rola
	ora	rest
	stb	rest
	eora	_moto_shift_invert
	sta	,u
	leau	2,u
	dec	count
	bne	00002$
00003$:
	lda	_moto_shift_last
	beq	00004$
	lda	rest
	eora	_moto_shift_invert
	sta	,u
	leau	2,u
00004$:
	ldb	_moto_shift_width
	leay	b,y
	dec	_moto_shift_lines
	bne	line
	puls	y,u,pc