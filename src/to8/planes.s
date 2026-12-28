;--------------------------------------------------------------------------
;  planes.s - copy and fill both planes of a video page of the TO8, TO8D and TO9+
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

CART	.equ	0xe7e6	; RAM at 0x0000 instead of the ROM. bits 0 - 4: page, 5: on, 6: writable
PLANE	.equ	0x2000	; distance of the planes

	.area	DATA
saved_cart:
	.ds	1
saved_cc:
	.ds	1

	.area	CODE

	.globl	_moto_page_map
	.globl	_moto_page_unmap
	.globl	_moto_picture
	.globl	_moto_plane_fill
	.globl	_moto_draw_page

; Interrupts have to be disabled while the RAM replaces the ROM. The functions
; below only do this for one line at a time.
_moto_page_map::
	tfr	cc,a
	orcc	#0x50
	sta	saved_cc
	lda	CART
	sta	saved_cart
	lda	_moto_draw_page
	sta	CART
	rts

_moto_page_unmap::
	lda	saved_cart
	sta	CART
	lda	saved_cc
	tfr	a,cc
	rts

; b: column, stack: y, width, height, address of the data
_moto_picture::
	pshs	y,u
	lda	6,s
	bsr	locate
	ldy	9,s
00001$:
	bsr	_moto_page_map
	pshs	u
	ldb	9,s		; width
00002$:
	lda	,y+
	sta	,u+
	decb
	bne	00002$
	ldu	,s
	leau	PLANE,u
	ldb	9,s
00003$:
	lda	,y+
	sta	,u+
	decb
	bne	00003$
	puls	u
	leau	40,u
	bsr	_moto_page_unmap
	dec	8,s		; height
	bne	00001$
	puls	y,u,pc

; b: column, stack: y, width, height, plane, value
_moto_plane_fill::
	pshs	y,u
	lda	6,s
	bsr	locate
	tst	9,s
	beq	00002$
	leau	PLANE,u
00002$:
	bsr	_moto_page_map
	lda	10,s
	pshs	u
	ldb	9,s		; width
00003$:
	sta	,u+
	decb
	bne	00003$
	puls	u
	leau	40,u
	bsr	_moto_page_unmap
	dec	8,s		; height
	bne	00002$
	puls	y,u,pc

; a: y, b: column -> u: address in the first plane
locate:
	pshs	b
	ldb	#40
	mul
	addb	,s+
	adca	#0
	tfr	d,u
	rts
