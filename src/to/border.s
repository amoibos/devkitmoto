;--------------------------------------------------------------------------
;  border.s - border color of Thomson TO computers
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

	.globl	_moto_border

; b: color
_moto_border::
	lda	MODEL
	cmpa	#2
	blo	00002$
; The bits of PRC select the ROM and control the keyboard on these computers.
	andb	#0x0f
	cmpa	#2
	beq	00001$		; SYS2R is something else on the TO9.
	pshs	b
	ldb	SYS2R
	andb	#0xf0
	orb	,s+
00001$:
	stb	SYS2
	rts
00002$:
	eorb	#0x08		; bit 2: 0 for the colors 8 - 15
	tfr	b,a
	andb	#0x07
	lslb
	lslb
	lslb
	lslb
	anda	#0x08
	lsra
	pshs	a
	orb	,s+
	pshs	b
	lda	PRC
	anda	#0x8b
	ora	,s+
	sta	PRC
	rts
