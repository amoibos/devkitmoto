"""Run gfxtest in uCsim with banked video memory, compare the result with a model.

usage: gfx.py build/mo5/gfxtest       The name of the directory selects the computer.
"""
import os, re, shutil, subprocess, sys
EXE = '.exe' if os.name == 'nt' else ''
# directory of the SDCC programs, default: search in PATH
BIN = os.environ.get('SDCC_BIN') or os.path.dirname(shutil.which('sdcc') or sys.exit('SDCC not found: set SDCC_BIN'))
UCSIM = os.environ.get('UCSIM_M6809', os.path.join(BIN, 'ucsim_m6809'))
prog = os.path.abspath(sys.argv[1])
TO = os.path.basename(os.path.dirname(prog)).startswith('to')
ORG, VRAM, PRC = (0x7000, 0x4000, 0xe7c3) if TO else (0x2600, 0x0000, 0xa7c0)
HERE = os.path.dirname(os.path.abspath(__file__))
os.chdir(os.path.dirname(prog))


# --- model -------------------------------------------------------------------
def attr(fg, bg):
    if TO:
        return (fg & 7) << 3 | bg & 7 | (not fg & 8) << 6 | (not bg & 8) << 7
    return fg << 4 | bg


pix = [[0] * 320 for _ in range(200)]
col = [[attr(7, 4)] * 40 for _ in range(200)]
cur = attr(7, 0)


def pset(x, y):
    if 0 <= x < 320 and 0 <= y < 200:
        pix[y][x] = 1
        col[y][x // 8] = cur


def rect(x, y, w, h):
    for j in range(y, min(y + h, 200)):
        for i in range(x, min(x + w, 320)):
            pset(i, j)


def line(x0, y0, x1, y1):
    dx, dy = abs(x1 - x0), abs(y1 - y0)
    sx, sy = (1 if x1 >= x0 else -1), (1 if y1 >= y0 else -1)
    err = dx // 2 if dx > dy else -(dy // 2)
    while True:
        pset(x0, y0)
        if (x0, y0) == (x1, y1):
            return
        e = err
        if e > -dx:
            err -= dy
            x0 += sx
        if e < dy:
            err += dx
            y0 += sy


def cells(c, y, w, h, data=None):
    for j in range(h):
        for i in range(w):
            col[y + j][c + i] = cur
            if data is not None:
                b = data[j * w + i]
                for k in range(8):
                    pix[y + j][(c + i) * 8 + k] = b >> (7 - k) & 1


def table(name):
    src = open(os.path.join(HERE, 'gfxtest.c')).read()
    body = src[src.index(name):]
    return [tuple(map(int, m.split(','))) for m in re.findall(r'\{([-\d, ]+)\}', body[body.index('= {') + 3:body.index('};')])]


pset(0, 0)
pset(319, 199)
for i in range(16):
    cur = attr(i, 15 - i)
    cells(i * 2, 120, 2, 8)
    pset(i * 17 + 3, 130 + i)
cur = attr(15, 8)
R, L = table('} rects[]'), table('lines[][4]')
assert len(R) == 20 and len(L) == 10
for r in R:
    rect(*r)
cur = attr(14, 1)
for l in L:
    line(*l)
P = [0x81, 0x42, 0x24, 0x18, 0xff, 0x01]
cells(38, 100, 2, 3, P)
cells(0, 197, 1, 3, P)
cells(20, 60, 3, 4, [0x5a] * 12)
cells(0, 199, 40, 1, [0xf0] * 40)
pix[45][12] = pix[151][160] = 0


def sprite(x, y, w, data, mask, a, amask):
    for j in range(len(data) // w):
        if not 0 <= y + j < 200:
            continue
        for i in range(w * 8):
            if 0 <= x + i < 320 and mask[j * w + i // 8] >> (7 - i % 8) & 1:
                pix[y + j][x + i] = data[j * w + i // 8] >> (7 - i % 8) & 1
                c = (x + i) // 8
                col[y + j][c] = col[y + j][c] & ~amask | a & amask


def array(name):
    src = open(os.path.join(HERE, 'gfxtest.c')).read()
    return [int(n, 16) for n in re.findall('0x[0-9a-f]+', re.search(r' %s\[\] = \{([^}]*)\}' % name, src)[1])]


BIG, MASK, SMALL, PLACES = array('big'), array('big_mask'), array('small'), table('places[][2]')
assert (len(BIG), len(MASK), len(SMALL), len(PLACES)) == (14, 14, 5, 46)
FG = attr(15, 0) ^ attr(0, 0)
for i, (x, y) in enumerate(PLACES):
    sprite(x, y, 2, BIG, MASK, attr(12, 3), 0xff)
    # 16 bit overflow in the program, but outside of the screen in any case
    x, y = ((v + d + 0x8000) % 0x10000 - 0x8000 for v, d in ((x, 5), (y, 4)))
    sprite(x, y, 1, SMALL, SMALL, attr(10, 0), (FG, 0, FG, FG ^ 0xff)[i % 4])
# --- simulator ---------------------------------------------------------------
# the byte at 0xfff0 identifies the computer
SYS2, SYS2R, NEW = PRC & 0xff00 | 0xdd, PRC & 0xff00 | 0xe4, 2 if TO else 1
FIRE = (0x40, ':E'), (0x80, 'J5')    # joystick buttons, expected output
TO8 = os.path.basename(os.path.dirname(prog)) == 'to8'
for model in (3, 6) if TO8 else (1, 2, 3, 6) if TO else (0, 1):
    open('gfxmon.asm', 'w', newline='\n').write('''	.area	MON (ABS)
	.org	0xf000
init:	lds	#0x9f00
	lda	#0xfe
	sta	0x%04x
	ldu	#0x5678
	ldy	#0x1234
	jsr	0x%04x
	cmpu	#0x5678
	bne	.
	cmpy	#0x1234
	bne	.
	ldb	#0x23
	bsr	out
	lda	#0x73
	sta	0xffef
	bra	.
swih:	ldx	10,s
	leax	1,x
	stx	10,s
	ldb	2,s
	bsr	out
	rti
out:	lda	#0x70
	sta	0xffef
	stb	0xffef
	rts
	.org	0x%04x
	.db	0xd9
	.org	0xfff0
	.db	%d
	.org	0xfffa
	.dw	swih
	.org	0xfffe
	.dw	init
	.org	0x%04x
	.db	0xa5,%d
''' % (PRC, ORG, SYS2R, model, PRC & 0xff00 | 0xcc, FIRE[model & 1][0]) + ('	.org	0xe803\n	jmp	out\n' if TO else ''))
    for a in (['sdas6809', '-plosgff', 'gfxmon.rel', 'gfxmon.asm'], ['sdld6809', '-n', '-i', 'gfxmon.ihx', 'gfxmon.rel']):
        subprocess.run([os.path.join(BIN, a[0]) + EXE] + a[1:], check=True)
    h = [l for f in (prog + '.ihx', 'gfxmon.ihx') for l in open(f).read().split() if not l.startswith(':00000001')]
    open('gfxsim.ihx', 'w', newline='\n').write('\n'.join(h + [':00000001FF']) + '\n')
    cmd = ['set error non-classified off', 'set error unknown_code off', 'set error memory off',
           'memory create chip vram 0x4000 8',
           'memory create banker rom 0x%04x 1 rom 0x%04x 0x%04x' % (PRC, VRAM, VRAM + 0x1fff),
           'memory create bank rom 0x%04x 0 vram 0' % VRAM, 'memory create bank rom 0x%04x 1 vram 0x2000' % VRAM,
           'fill vram 0 0x3fff 0x99',
           'set hw simif rom 0xffef', 'reset', 'step 60000000 vclk', 'state',
           'dump /h vram 0 0x3fff 16', 'dump /h rom 0x%04x 0x%04x' % (PRC, PRC), 'dump /h rom 0x%04x 0x%04x' % (SYS2, SYS2), 'quit']
    o = subprocess.run([UCSIM + EXE, '-tM6809', 'gfxsim.ihx'], input='\n'.join(cmd) + '\n', stdout=subprocess.PIPE,
                       stderr=subprocess.STDOUT, encoding='latin-1').stdout
    open('gfxsim.log', 'w').write(o)
    text = o[o.find('words read'):o.find('Stop at')]
    # hide cursor, five results, buffers unharmed, joysticks, end
    assert '\x1401100B%s#' % FIRE[model & 1][1] in text.replace('\r', ''), repr(text)
    dump = {}
    # up to 16 bytes, the text after them is ignored
    for m in re.finditer(r'^\s*(?:0x)?([0-9a-f]{4,6})((?: [0-9a-f]{2}){1,16})', o[o.find('Stop at'):], re.M):
        for i, b in enumerate(m[2].split()):
            dump.setdefault(int(m[1], 16) + i, int(b, 16))
    bad = 0
    for y in range(200):
        for c in range(40):
            a = y * 40 + c
            want = (col[y][c], int(''.join(map(str, pix[y][c * 8:c * 8 + 8])), 2))
            got = (dump[a], dump[a + 0x2000])
            if got != want:
                bad += 1
                if bad < 10:
                    print('line %d column %d: attribute, pixels %02x %02x instead of %02x %02x' % ((y, c) + got + want))
    assert not bad, '%d bytes differ' % bad
    # nothing behind the screen was changed
    assert all(dump[b + i] == 0x99 for b in (0, 0x2000) for i in range(8000, 8192))
    # border green, other bits unchanged, pixels selected
    if model < NEW:
        want = 0xfe & 0x8b | 2 << 4 | 4 | 1 if TO else 0xfe & 0xe1 | 2 << 1 | 1
    else:
        want = 0xff
        # the upper bits come from SYS2R, but not on the TO9
        assert dump[SYS2] == (2 if TO and model == 2 else 0xd2), '%02x' % dump[SYS2]
    assert dump[PRC] == want, '%02x %02x' % (dump[PRC], want)
    print('graphics test passed, model %d, %d pixels set, %s' % (model, sum(map(sum, pix)), re.search(r'Total time[^\n]*', o)[0]))
