;--------------------------------------------------------------------------
;  sprdraw.s - show and hide sprites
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

	.globl	_moto_sprite_show
	.globl	_moto_sprite_hide

; moto_sprite_t in motogfx.h
WIDTH	.equ	0
HEIGHT	.equ	1
ATTR	.equ	6
ATTRMASK .equ	7
BUFFER	.equ	8
NEWADDR	.equ	10		; address, columns, lines
NEWCOLS	.equ	12
SHOWN	.equ	14		; the same
COLS	.equ	16
LINES	.equ	17

; The buffer starts with 2 bytes for each byte of the screen: the mask of the pixels
; to keep, and the pixels. The old pixels follow at 2 * (width + 1) * height, then
; the old attributes.

; y: sprite -> d: address of the old pixels
	.macro	OLD
	lda	WIDTH,y
	inca
	ldb	HEIGHT,y
	mul
	lslb
	rola
	addd	BUFFER,y
	.endm

; x: sprite
_moto_sprite_show::
	pshs	y,u
	tfr	x,y
	lbsr	hide
	lda	NEWCOLS,y
	lbeq	done
	ldd	NEWADDR,y
	std	SHOWN,y
	ldd	NEWCOLS,y
	std	COLS,y

; stack: 0 lines, 1 columns, 2 distance to the next line, 3 attribute bits to keep,
; 4 bits to set, 5 sprite
	pshs	y
	lda	ATTRMASK,y
	ldb	ATTR,y
	andb	ATTRMASK,y
	coma
	pshs	d
	ldb	#40
	subb	COLS,y
	pshs	b
	lda	LINES,y
	ldb	COLS,y
	pshs	d
	OLD
	ldu	SHOWN,y
	ldx	BUFFER,y
	tfr	d,y
00001$:
	ldb	1,s
00002$:
	lda	,u
	sta	,y+
	anda	,x+
	ora	,x+
	sta	,u+
	decb
	bne	00002$
	ldb	2,s
	leau	b,u
	dec	,s
	bne	00001$

	ldb	3,s
	incb
	beq	00006$
	COLORS
	ldx	5,s
	lda	LINES,x
	sta	,s
	ldu	SHOWN,x
	ldx	BUFFER,x
00003$:
	lda	1,s
	pshs	a
00004$:
	lda	,u
	sta	,y+
	ldb	,x++
	incb
	beq	00005$		; no pixel of the sprite
	anda	4,s
	ora	5,s
00005$:
	sta	,u+
	dec	,s
	bne	00004$
	leas	1,s
	ldb	2,s
	leau	b,u
	dec	,s
	bne	00003$
	PIXELS
00006$:
	leas	7,s
done:
	puls	y,u,pc

; x: sprite
_moto_sprite_hide::
	pshs	y,u
	tfr	x,y
	bsr	hide
	puls	y,u,pc

; y: sprite, unchanged
hide:
	lda	COLS,y
	beq	00002$
	pshs	y
	ldb	#40
	subb	COLS,y
	pshs	d
	OLD
	tfr	d,x
	bsr	restore
	lda	ATTRMASK,y
	beq	00001$
	COLORS
	bsr	restore
	PIXELS
00001$:
	clr	COLS,y
	leas	4,s
00002$:
	rts

; Copy a rectangle from x to the screen. y: sprite, unchanged
; stack: 0 lines, 1 return address, 3 columns, 4 distance to the next line, 5 sprite
restore:
	ldu	SHOWN,y
	lda	LINES,y
	pshs	a
00001$:
	ldb	3,s
	lsrb			; the carry is not changed until 00003$
	beq	00003$
00002$:
	ldy	,x++
	sty	,u++
	decb
	bne	00002$
00003$:
	bcc	00004$
	lda	,x+
	sta	,u+
00004$:
	ldb	4,s
	leau	b,u
	dec	,s
	bne	00001$
	leas	1,s
	ldy	4,s
	rts
