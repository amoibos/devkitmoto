;--------------------------------------------------------------------------
;  pixel.s - set, clear and read pixels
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

	.globl	_moto_pset
	.globl	_moto_preset
	.globl	_moto_point
	.globl	_moto_attr

; x: x, stack: y. Nothing is drawn outside of the screen.
_moto_pset::
	pshs	u
	ldb	4,s
	bsr	locate
	bcs	00001$
	ora	,u
	sta	,u
	COLORS
	ldb	_moto_attr
	stb	,u
	ora	#0x01
	sta	PRC
00001$:
	puls	u,pc

; x: x, stack: y
_moto_preset::
	pshs	u
	ldb	4,s
	bsr	locate
	bcs	00001$
	coma
	anda	,u
	sta	,u
00001$:
	puls	u,pc

; x: x, stack: y -> b: 0 or 1
_moto_point::
	pshs	u
	ldb	4,s
	bsr	locate
	ldb	#0
	bcs	00001$
	anda	,u
	beq	00001$
	incb
00001$:
	puls	u,pc

; x: x, b: y -> u: address, a: mask, carry set if outside of the screen. Destroys b, x.
locate:
	cmpx	#320
	bhs	00001$
	cmpb	#200
	bhs	00001$
	pshs	x
	lda	#40
	mul
	addd	#VRAM
	tfr	d,u
	ldd	,s
	lsra
	rorb
	lsrb
	lsrb
	leau	b,u
	puls	d
	andb	#0x07
	ldx	#masks
	lda	b,x
	andcc	#0xfe
	rts
00001$:
	orcc	#0x01
	rts

	.area	CONST
masks:
	.db	0x80, 0x40, 0x20, 0x10, 0x08, 0x04, 0x02, 0x01
