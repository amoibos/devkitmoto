;--------------------------------------------------------------------------
;  disk.s - read a sector of a floppy disk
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

; Variables of the monitor
DKOPC	.equ	MONITOR + 0x48	; operation, 2: read
DKDRV	.equ	MONITOR + 0x49
DKTRK	.equ	MONITOR + 0x4a	; two bytes
DKSEC	.equ	MONITOR + 0x4c
DKSTA	.equ	MONITOR + 0x4e	; error
DKBUF	.equ	MONITOR + 0x4f	; two bytes

	.area	CODE

	.globl	_moto_disk_sector

; b: drive, stack: track, sector, buffer -> b: 0 or error
_moto_disk_sector::
	pshs	dp,y,u
	; Find the ROM of the controller like the monitor does. The variable DKFLG
	; is not sufficient: it is 0 if the computer was started without a disk.
	ldx	#DKROM
	lda	#0x55
	adda	,x+
	adda	,x+
	adda	,x+
	cmpa	,x
	bne	00003$
	stb	DKDRV
	clr	DKTRK
	lda	7,s
	sta	DKTRK + 1
	lda	8,s
	sta	DKSEC
	ldd	9,s
	std	DKBUF
	lda	#3		; attempts
	pshs	a
00001$:
	lda	#2
	sta	DKOPC
	jsr	DKCO
	bcc	00002$
	dec	,s
	bne	00001$
	leas	1,s
	ldb	DKSTA
	bne	00004$
00003$:
	ldb	#0xff
00004$:
	puls	dp,y,u,pc
00002$:
	leas	1,s
	clrb
	puls	dp,y,u,pc
