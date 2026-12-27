;--------------------------------------------------------------------------
;  vsync.s - wait for the vertical blanking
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

	.globl	_moto_vsync

; Each loop waits for a bit more than a frame (20000 cycles, 18 per iteration) at most,
; as some emulators do not have this register on the TO7/70.
_moto_vsync::
	ldx	#1200
00001$:
	tst	VSYNC
	bmi	00002$
	leax	-1,x
	bne	00001$
00002$:
	ldx	#1200
00003$:
	tst	VSYNC
	bpl	00004$
	leax	-1,x
	bne	00003$
00004$:
	rts
