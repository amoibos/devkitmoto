"""Decode a cassette file and run it twice on a fake monitor in uCsim.
Programs for TO computers are also run from their cartridge.

This is not a replacement for a test on a real computer: the monitor calls
are implemented from their documentation.

usage: run.py build/mo5/hello [any]     any: do not check the output of hello
The name of the directory selects the computer.
"""
import os, subprocess, sys
ROOT = os.path.join(os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__)))), 'sdcc')
BIN = os.environ.get('SDCC_BIN', os.path.join(ROOT, 'build', 'bin'))
UCSIM = os.environ.get('UCSIM_M6809', os.path.join(ROOT, 'build', 'sim', 'ucsim', 'src', 'sims', 'm6809.src', 'ucsim_m6809'))
prog = os.path.abspath(sys.argv[1])
name = os.path.basename(prog)[:8].upper()
TO = os.path.basename(os.path.dirname(prog)).startswith('to')
ORG, STACK, DP, VARS, IO = (0x7000, 0xdecf, 0x61, 0x60f0, 0xe7c0) if TO else (0x2600, 0x20cc, 0x21, 0x2080, 0xa7c0)
os.chdir(os.path.dirname(prog))


def run(*a, **k):
    if os.sep not in a[0]:
        a = (os.path.join(BIN, a[0]),) + a[1:]
    if os.name == 'nt':
        a = (a[0] + '.exe',) + a[1:]
    p = subprocess.run(a, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, encoding='latin-1', **k)
    if p.returncode and a[0].find('ucsim') < 0:
        sys.exit(' '.join(a) + '\n' + p.stdout)
    return p.stdout


# --- fake monitor and BASIC -------------------------------------------------
MON = '''	.area	MON (ABS)
	.org	0xf000
; BASIC: calls the program twice, checks what has to be preserved
basic:	lds	#STACK
	lda	#2
	pshs	a
again:	lda	#DPAGE
	tfr	a,dp
	ldy	#0x1234
	ldu	#0x5678
	jsr	ORIGIN
	cmps	#STACK-1
	bne	bad
	cmpy	#0x1234
	bne	bad
	cmpu	#0x5678
	bne	bad
	tfr	dp,a
	cmpa	#DPAGE
	bne	bad
	ldx	#okmsg
	bsr	puts
	dec	,s
	bne	again
	bra	stop
bad:	ldx	#badmsg
	bsr	puts
stop:	lda	#0x73
	sta	0xffef
	bra	.
puts:	ldb	,x+
	beq	pute
	bsr	out
	bra	puts
pute:	rts
out:	lda	#0x70
	sta	0xffef
	stb	0xffef
	rts
; monitor call: the function code follows swi. Clobbers all registers but s.
swih:	ldx	10,s
	lda	,x+
	stx	10,s
	ldu	#IO
	cmpa	#0x02
	beq	putc
	cmpa	#0x0a
	beq	getc
	cmpa	#0x08
	beq	beep
	ldx	#badmsg
	bsr	puts
	bra	stop
putc:	ldb	2,s
	bsr	out
	bra	trash
beep:	ldb	#0x7e
	bsr	out
	bra	trash
; every other call finds no key
getc:	ldx	#VARS
	com	,x
	bne	nokey
	ldy	1,x
	ldb	,y+
	sty	1,x
	stb	2,s
	bra	trash
nokey:	clr	2,s
trash:	ldd	#0xdead
	sta	1,s
	sta	3,s
	std	4,s
	std	6,s
	std	8,s
	rti
okmsg:	.db	10
	.ascii	"[BASIC ok]"
	.db	10,0
badmsg:	.ascii	"[BASIC: BAD STATE]"
	.db	10,0
keys:	.ascii	"Ab"
	.db	13
	.ascii	"Cd"
	.db	13
init:	ldd	#keys
	std	VARS+1
	clr	VARS
	lbra	basic
; monitor calls of TO computers
toputc:	lbsr	out
	ldd	#0xdead
	bra	totr
togetc:	ldx	#VARS
	com	,x
	bne	tono
	ldy	1,x
	ldb	,y+
	sty	1,x
	bra	totr
tono:	clrb
totr:	lda	#0xde
	ldx	#0xdead
	tfr	x,y
	tfr	x,u
	tfr	a,dp
	rts
; start from a cartridge: the menu checks the header, the program ends with a reset
romst:	ldd	#keys
	std	VARS+1
	clr	VARS
	lda	VARS+3
	cmpa	#0x5a
	beq	romend
	lda	#0x5a
	sta	VARS+3
	lda	#0x55
	ldx	#0
romsum:	adda	,x+
	cmpx	#0x1a
	bne	romsum
	cmpa	,x
	lbne	bad
	lds	#0x60cc
	ldx	0x001e
	jmp	,x
romend:	ldx	#okmsg
	lbsr	puts
	lbra	stop
	.org	0xfffa
	.dw	swih
	.org	0xfffe
	.dw	START
'''


def monitor(start):
    m = ''.join('%s = 0x%04x\n' % x for x in (('ORIGIN', ORG), ('STACK', STACK), ('DPAGE', DP), ('VARS', VARS), ('IO', IO)))
    m += MON.replace('START', start)
    if TO:
        m += '	.org	0xe803\n	jmp	toputc\n	jmp	togetc\n'
    open('mon.asm', 'w', newline='\n').write(m)
    run('sdas6809', '-plosgff', 'mon.rel', 'mon.asm')
    run('sdld6809', '-n', '-i', 'mon.ihx', 'mon.rel')
    return [l for l in open('mon.ihx').read().split() if not l.startswith(':00')]



# --- independent decoder ------------------------------------------------------
k = open(prog + '.k7', 'rb').read()
p, blocks = 0, []
while TO and p < len(k):
    assert k[p:p + 18] == b'\xff' * 16 + b'\x01\x3c', p
    t, n = k[p + 18], k[p + 19]
    d = k[p + 20:p + 21 + n]
    assert len(d) == n + 1 and sum(k[p + 18:p + 20 + n]) & 255 == d[-1], 'checksum'
    blocks.append((t, d[:-1]))
    p += 21 + n
while p < len(k):
    assert k[p:p + 18] == b'\x01' * 16 + b'\x3c\x5a', p
    t, n = k[p + 18], k[p + 19] or 256
    d = k[p + 20:p + 20 + n - 1]
    assert len(d) == n - 1 and sum(d) & 255 == 0, 'checksum'
    blocks.append((t, d[:-1]))
    p += 20 + n - 1
assert [b[0] for b in blocks] == [0] + [1] * (len(blocks) - 2) + [255]
assert blocks[0][1] == (name.ljust(8) + 'BIN').encode() + (b'\x02\0\xff\0\0\0\0\0\0' if TO else b'\x02\0\0') and blocks[-1][1] == b''
data = b''.join(b[1] for b in blocks[1:-1])
assert data == open(prog + '.bin', 'rb').read()
q, mem = 0, {}
while data[q] == 0:
    n, a = int.from_bytes(data[q + 1:q + 3], 'big'), int.from_bytes(data[q + 3:q + 5], 'big')
    for i, x in enumerate(data[q + 5:q + 5 + n]):
        mem[a + i] = x
    print('part %04x..%04x' % (a, a + n - 1))
    q += 5 + n
assert data[q:q + 3] == b'\xff\0\0' and q + 5 == len(data)
print('exec', data[q + 3:].hex(), 'blocks', len(blocks), 'k7 bytes', len(k))
assert data[q + 3:].hex() == '%04x' % ORG and min(mem) == ORG

# --- run ------------------------------------------------------------------------
def simulate(mem, start, names, returns):
    lines = []
    for a in sorted(mem):
        r = [1, a >> 8, a & 255, 0, mem[a]]
        lines.append(':' + bytes(r + [-sum(r) & 255]).hex().upper())
    open('sim.ihx', 'w', newline='\n').write('\n'.join(lines + monitor(start) + [':00000001FF']) + '\n')
    cmd = ''.join(l + '\n' for l in ('set error non-classified off', 'set error unknown_code off', 'set error memory off',
                                     'set hw simif rom 0xffef', 'reset', 'step 20000000 vclk', 'state', 'quit'))
    o = run(UCSIM, '-tM6809', 'sim.ihx', input=cmd)
    o = o[o.find('words read'):o.find('Stop at')]
    print(o)
    if len(sys.argv) < 3:
        for x in ['HELLO FROM DEVKITMOTO'] + ['HELLO %s, 6809 * 2 = 13618' % n for n in names]:
            assert x in o, x
    assert o.count('[BASIC ok]') == returns and 'BAD' not in o


simulate(mem, 'init', ('Ab', 'Cd'), 2)
if TO:
    rom = open(prog + '.rom', 'rb').read()
    assert len(rom) == 0x4000 and rom[:len(name) + 2] == b' ' + name.encode() + b'\x04' and rom[0x20:0x22] == b'\xa5\x5a'
    print('cartridge')
    simulate(dict(enumerate(rom)), 'romst', ('Ab',), 1)
print('test passed')
