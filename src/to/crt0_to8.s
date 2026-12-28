;--------------------------------------------------------------------------
;  crt0_to8.s - startup code for programs loaded into the RAM of a Thomson TO8, TO8D or TO9+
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

; The first module on the linker command line determines the order of the areas.
; Data follows the code, so a program is a single block in memory.
	.area	HOME
	.area	GSINIT
	.area	GSFINAL
	.area	CONST
	.area	INITIALIZER
	.area	CODE
	.area	DATA
	.area	INITIALIZED

; Called from BASIC by EXEC, or by the loader of a cartridge.
; dp belongs to BASIC and the monitor. The stack of BASIC already is at the
; end of the RAM, so it is used by the program, too.
	.area	HOME
__start::
	pshs	cc,dp,y,u
	jsr	___sdcc_external_startup
	tstb
	bne	00001$		; skip initialization
	jsr	gsinit
00001$:
	jsr	_main
	puls	cc,dp,y,u,pc

	.area	GSINIT
gsinit:
	ldx	#s_DATA
	ldy	#l_DATA
	beq	00002$
00001$:
	clr	,x+
	leay	-1,y
	bne	00001$
00002$:
	ldx	#s_INITIALIZER
	ldu	#s_INITIALIZED
	ldy	#l_INITIALIZER
	beq	00004$
00003$:
	lda	,x+
	sta	,u+
	leay	-1,y
	bne	00003$
00004$:
; Other modules add their initialization here.

	.area	GSFINAL
	rts
