"""Run the examples (hello, graphics, game, modes, disk, banks, pen, mouse, sound,
picture) and test/*test.c
on all computers of the emulator Theodore and check the picture.

usage: THEODORE=path/theodore_libretro.dll python test/emu.py [directory]
The directory contains mo5/*.k7, to770/*.k7, to770/*.rom and to8/*.k7, default: build.
Results and pictures are written to build/emu.
"""
import cmath
import os
import re
import shutil
import struct
import subprocess
import sys
import zlib
from concurrent.futures import ThreadPoolExecutor

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
from thomson import BASIC, CURSOR, HEIGHT, MODELS, WIDTH, Thomson, native  # noqa: E402

BUILD = os.path.join(os.path.dirname(HERE), 'build')
PROGRAMS = 'hello', 'graphics', 'game'
TO8 = 'TO8', 'TO8D', 'TO9+'
MORE = 'modes', 'disk', 'disktest', 'banks', 'banktest', 'pen', 'mouse', 'mousetest', 'sound', 'soundtest', 'picture'
CYAN, BLUE = (0, 255, 255), (0, 0, 255)


# --- text ----------------------------------------------------------------------
class Text:
    """The font differs between the computers: learn it from the expected text."""

    def __init__(self):
        self.glyphs = {}

    @staticmethod
    def cell(t, row, column):
        p = [t.pixel(column * 8 + x, row * 8 + y) for y in range(8) for x in range(8)]
        return tuple(c != t.pixel(319, 199) for c in p)

    def check(self, t, lines):
        for row, line in enumerate(lines):
            for column, char in enumerate(line.ljust(40)):
                glyph = self.cell(t, row, column)
                where = 'line %d column %d: %r' % (row, column, char)
                assert any(glyph) == (char != ' '), where
                assert self.glyphs.setdefault(char, glyph) == glyph, where
        assert len(set(self.glyphs.values())) == len(self.glyphs), 'different characters look the same'


# --- picture of examples/graphics.c, as color numbers ----------------------------
def picture():
    p = [[0] * 320 for _ in range(200)]

    def rect(x, y, w, h, c):
        for j in range(y, y + h):
            p[j][x:x + w] = [c] * w

    for i in range(16):
        rect(32 + i * 16, 8, 16, 16, i)
        for y in range(28, 44):
            for x in range(32 + i * 16, 48 + i * 16, 2):
                p[y][x] = i
    for x1 in range(0, 161, 16):
        x, y, dx, dy = 0, 50, x1, 48
        err = dx // 2 if dx > dy else -(dy // 2)
        while True:
            p[y][x] = 3
            if (x, y) == (x1, 98):
                break
            e = err
            if e > -dx:
                err -= dy
                x += 1
            if e < dy:
                err += dx
                y += 1
    rect(203, 53, 90, 41, 10)
    # The rectangle is 221 to 274, but recolors the pixels set in the same groups of 8.
    rect(216, 61, 64, 25, 1)
    rect(0, 102, 320, 1, 6)
    rect(0, 199, 320, 1, 6)
    return p


BALL = (0x07e0, 0x1ff8, 0x3ffc, 0x79fe, 0x71fe, 0xe3ff, 0xe7ff, 0xffff,
        0xffff, 0xffff, 0xffff, 0x7ffe, 0x7ffe, 0x3ffc, 0x1ff8, 0x07e0)


class Graphics:
    def __init__(self, t):
        raw = [self.raw(t, 40 + i * 16, 16) for i in range(16)]
        rgb = [t.pixel(40 + i * 16, 16) for i in range(16)]
        assert rgb[:8] == [tuple(255 * (i >> k & 1) for k in range(3)) for i in range(8)], rgb[:8]
        assert len(set(rgb)) == 16, 'colors are not different: %s' % rgb
        self.color = [struct.pack('=H', c) * 2 for c in raw]
        self.background = [self.row(r) for r in picture()]
        self.last = None

    @staticmethod
    def raw(t, x, y):
        return struct.unpack_from('=H', t.frame, 2 * ((16 + 2 * y) * WIDTH + 16 + 2 * x))[0]

    def row(self, colors):
        return b''.join(self.color[c] for c in colors)

    def expected(self, column, y):
        rows = list(self.background)
        for i, b in enumerate(BALL):
            line = [0] * 320
            line[column * 8:column * 8 + 16] = [15 * (b >> (15 - k) & 1) for k in range(16)]
            rows[y + i] = self.row(line)
        return rows

    @staticmethod
    def mixed(row, new, old):
        return any(row == new[:i] + old[i:] for i in range(0, len(row) + 1, 4))

    def ball(self, t):
        """Check the picture, return the position of the ball."""
        for y in (-8, -1, 0, 100, 199, 207):
            for x in (-8, -1, 320, 327):
                assert t.pixel(x, y) == BLUE, 'border'
        rows = [t.frame[2 * ((16 + 2 * y) * WIDTH + 16):2 * ((16 + 2 * y) * WIDTH + 656)] for y in range(200)]
        # The emulator returns the picture at any time, so it can consist of the new
        # picture up to some point of a line and of the last one after it. If that is above
        # the ball, there are several possible new positions.
        possible = set()
        if self.last:
            for c, y in self.last:
                old = self.expected(c, y)
                for p in [(c, y)] + [(c + i, y + j) for i in (-1, 1) for j in (-2, 2)]:
                    if 0 <= p[0] <= 38 and 103 <= p[1] <= 183:
                        new = self.expected(*p)
                        cut = next((i for i in range(200) if rows[i] != new[i]), 200)
                        if cut == 200:
                            possible = {p}
                            break
                        if self.mixed(rows[cut], new[cut], old[cut]) and rows[cut + 1:] == old[cut + 1:]:
                            possible.add(p)
        else:
            possible = {(c, y) for c in range(39) for y in range(104, 184, 2) if rows == self.expected(c, y)}
        self.last = possible
        if possible:
            return min(possible)
        bad = [i for i in range(200) if rows[i] != self.background[i]]
        raise AssertionError('wrong picture, not background: lines %s' % bad)


# --- examples/game.c ---------------------------------------------------------------
class Game:
    # colors as RGB565. Orange differs between the computers.
    RAW = {0: 0x0000, 2: 0x07e0, 3: 0xffe0, 4: 0x001f, 6: 0x07ff, 7: 0xffff, 8: 0xce59, 9: 0xe492}
    ORANGE, FIRE, BALL = 15, 9, 3

    def __init__(self, t):
        self.t = t
        src = open(os.path.join(HERE, '..', 'examples', 'game.c')).read()
        self.data = {n: [int(v, 16) for v in re.findall('0x[0-9a-f]+', body)]
                     for n, body in re.findall(r' (\w+)\[\] = \{([^}]*)\}', src)}
        self.fg = [[7] * 40 for _ in range(200)]
        self.bg = [[0] * 40 for _ in range(200)]
        self.bits = [[0] * 40 for _ in range(200)]
        random = 1
        for y in range(48, 200, 2):
            random = random * 141 + 3 & 255
            column = random % 40
            random = random * 141 + 3 & 255
            self.fg[y][column], self.bits[y][column] = (7, 6, 8, 8)[random & 3], 0x80 >> (random >> 5)
        self.bits[46] = [0xff] * 40
        self.frames, self.incomplete, self.path = 0, 0, []
        self.last, self.waiting, self.score = None, [], 0

    def row(self, y, sprites=()):
        """Pixels of a line. sprites: x, bytes, mask, color"""
        fg, bits = list(self.fg[y]), list(self.bits[y])
        for x, data, mask, color in sprites:
            n, shift = len(data) + 1, x & 7
            d, m = (int.from_bytes(bytes(v), 'big') << 8 >> shift for v in (data, mask))
            for i in range(n):
                db, mb = (v >> 8 * (n - 1 - i) & 255 for v in (d, m))
                if mb:
                    c = x // 8 + i
                    fg[c], bits[c] = color, bits[c] & ~mb | db
        return b''.join(self.color[fg[c] if bits[c] >> k & 1 else self.bg[y][c]]
                        for c in range(40) for k in range(7, -1, -1))

    def picture(self, ship, color, ball, score):
        p = list(self.background)
        for i in range(16, 24):
            p[i] = self.scores[score]
        for y in set(range(ship[1], ship[1] + 16)) | set(range(ball[1], ball[1] + 8)):
            p[y] = self.line(y, ship, color, ball)
        return p

    def find(self, rows, color):
        """Possible positions of the sprite with this color. It also recolors the background up to
        7 pixels left of it."""
        for y in range(48, 200):
            if self.color[color] in rows[y]:
                xs = [x for x in range(320) if rows[y][4 * x:4 * x + 4] == self.color[color]]
                return [(x, y) for x in range(max(0, xs[0] - 16), xs[0] + 8)]
        return []

    def exact(self, rows):
        """Ship, its color, ball, score, if the picture is complete."""
        color = self.FIRE if any(self.color[self.FIRE] in r for r in rows[48:]) else self.ORANGE
        if rows[16] not in self.scores:
            return None
        score = self.scores.index(rows[16])
        ships = [p for p in self.find(rows, color) if p[0] <= 304 and p[1] <= 184]
        balls = [p for p in self.find(rows, self.BALL) if p[0] <= 312 and p[1] <= 192]
        if not ships or not balls:
            return None
        # First use the lines containing only one of them.
        y, by = ships[0][1], balls[0][1]
        ships = [p for p in ships if all(self.line(j, p, color, None) == rows[j]
                                         for j in range(y, y + 16) if not by <= j < by + 8)]
        balls = [p for p in balls if all(self.line(j, None, color, p) == rows[j]
                                         for j in range(by, by + 8) if not y <= j < y + 16)]
        fitting = [(s, color, b, score) for s in ships for b in balls if self.picture(s, color, b, score) == rows]
        assert len(fitting) < 2
        return fitting[0] if fitting else None

    def line(self, y, ship, color, ball):
        """Line y with the ship and the ball, each of them can be None."""
        s, m, b = self.data['ship_pixels'], self.data['ship_mask'], self.data['ball_pixels']
        sprites = []
        if ball and 0 <= y - ball[1] < 8:
            i = y - ball[1]
            sprites.append((ball[0], b[i:i + 1], b[i:i + 1], self.BALL))
        if ship and 0 <= y - ship[1] < 16:
            i = 2 * (y - ship[1])
            sprites.append((ship[0], s[i:i + 2], m[i:i + 2], color))
        return self.row(y, sprites)

    def start(self):
        t = self.t
        orange = 0xee40 if t.model in ('MO6', 'PC128', 'TO8', 'TO8D', 'TO9', 'TO9+') else 0xec80
        self.color = {n: struct.pack('=H', c) * 2 for n, c in self.RAW.items()}
        self.color[self.ORANGE] = struct.pack('=H', orange) * 2
        self.background = [self.row(y) for y in range(200)]
        empty = self.color[0] * 320
        block = self.color[0] + self.color[2] * 6 + self.color[0]
        self.scores = [empty[:128] + block * n + empty[128 + 32 * n:] for n in range(33)]

    def run(self, frames, *joystick):
        """Run with these buttons, check every picture."""
        t = self.t
        t.joysticks[0] = set(joystick)
        for _ in range(frames):
            t.run(1)
            self.frames += 1
            assert t.pixel(-4, 100) == BLUE and t.pixel(323, 207) == BLUE, 'border'
            rows = [t.frame[2 * ((16 + 2 * y) * WIDTH + 16):2 * ((16 + 2 * y) * WIDTH + 656)] for y in range(200)]
            if self.last and rows == self.last[1]:
                state = self.last[0]
            else:
                state = self.exact(rows)
            if state is None:
                self.waiting.append(rows)
                continue
            # The pictures before this one consist of a part of it and the rest of the last one.
            for w in self.waiting:
                if not (self.last and len(self.waiting) == 1 and self.cut(w, rows, self.last[1])):
                    self.incomplete += 1
                    if os.environ.get('EMU_DEBUG'):
                        print(self.frames, len(self.waiting), state, self.last and self.last[0],
                              [i for i in range(200) if w[i] != rows[i]], [i for i in range(200) if self.last and w[i] != self.last[1][i]])
            self.waiting, self.last = [], (state, rows)
            self.path.append(state)
        return self.last and self.last[0]

    @staticmethod
    def cut(rows, new, old):
        i = next(i for i in range(200) if rows[i] != new[i])
        return Graphics.mixed(rows[i], new[i], old[i]) and rows[i + 1:] == old[i + 1:]

    def play(self):
        self.start()
        self.run(10)
        t = self.t
        t.joysticks[1] = {'left', 'up', 'fire'}      # must not have an effect
        ship, color, ball, score = self.run(10)
        assert (ship, color) == ((152, 120), self.ORANGE), 'start: %s' % (self.last[0],)
        t.joysticks[1] = set()
        for buttons, axis, limit in ((['left'], 0, 0), (['right'], 0, 304), (['up'], 1, 48), (['down'], 1, 184),
                                     (['left', 'up', 'fire'], 0, 0)):
            before = len(self.path)
            ship, color, ball, score = self.run(250 if t.model == 'TO7/70' else 150, *buttons)
            assert ship[axis] == limit, '%s: %s' % (buttons, ship)
            assert color == (self.FIRE if 'fire' in buttons else self.ORANGE), 'button'
            moved = [s[0] for s in self.path[before:]]
            if len(buttons) == 1:
                assert len({m[1 - axis] for m in moved}) == 1, 'moved in the wrong direction'
                assert len({m[axis] for m in moved}) > 15, 'does not move step by step'
        assert ship == (0, 48)
        target, frames = score + 3, 0
        while score < target:       # hunt the ball
            assert frames < 1500, 'did not catch the ball'
            buttons = [b for b, on in (('left', ball[0] < ship[0] - 3), ('right', ball[0] > ship[0] + 8),
                                       ('up', ball[1] < ship[1] - 3), ('down', ball[1] > ship[1] + 8)) if on]
            ship, color, ball, score = self.run(2, *buttons)
            frames += 2
        ship = self.run(250 if t.model == 'TO7/70' else 150, 'left')[0]
        self.run(5)
        t.keyboard(True, CURSOR['right'], 0, 0)
        moved = self.run(20)[0]
        t.keyboard(False, CURSOR['right'], 0, 0)
        assert moved[0] > ship[0] == 0 and moved[1] == ship[1], 'cursor key: %s, %s' % (ship, moved)
        self.run(20)
        limit = self.frames * 2 // 5 if t.model == 'TO7/70' else 0
        assert self.incomplete <= limit, '%d of %d frames incomplete' % (self.incomplete, self.frames)
        return '%d of %d frames incomplete' % (self.incomplete, self.frames) if self.incomplete else ''


# --- examples/to8/modes.c ------------------------------------------------------------
class Modes:
    """Pictures as 200 lines of 640 color numbers."""
    # brightness of the 16 levels in Theodore
    LEVEL = 0, 100, 127, 147, 163, 179, 191, 203, 215, 223, 231, 239, 243, 247, 251, 255
    TILE = '33333333 30000001 30222201 30211201 30211201 30222201 30000001 33333333'

    def __init__(self, t):
        self.t = t

    def check(self, name, picture, palette):
        def color(rgb):
            r, g, b = (self.LEVEL[v] for v in rgb)
            return struct.pack('=H', r << 8 & 0xf800 | g << 3 & 0x7e0 | b >> 3)
        colors, frame = [color(c) for c in palette], self.t.frame
        for y in range(200):
            start = 2 * ((16 + 2 * y) * WIDTH + 16)
            got, want = frame[start:start + 1280], b''.join(colors[c] for c in picture[y])
            if got != want:
                x = next(x for x in range(640) if got[2 * x:2 * x + 2] != want[2 * x:2 * x + 2])
                raise AssertionError('%s: line %d, pixel %d of 640' % (name, y, x))
            assert frame[start - 32:start] == colors[0] * 16, '%s: border' % name

    @staticmethod
    def box(p, column, y, w, h, c):
        for j in range(y, y + h):
            p[j][column * 16:(column + w) * 16] = [c] * (w * 16)

    @staticmethod
    def diagonal(p, width, c):
        n = 640 // width
        for i in range(100):
            for x in (i, width - 1 - i):
                p[100 + i][x * n:(x + 1) * n] = [c] * n

    def play(self, out):
        def empty(c=0):
            return [[c] * 640 for _ in range(200)]
        t = self.t
        shades = [(i, i, 4 + i // 2 if i < 8 else 15 - i // 2) for i in range(16)]
        four = [(0, 0, 3), (2, 5, 8), (12, 8, 4), (15, 15, 10)]
        t.run(150)

        p = empty()
        for i in range(16):
            self.box(p, 4 + i * 2, 20, 2, 60, i)
        self.diagonal(p, 160, 15)
        self.check('160 x 200', p, shades)
        t.png(out + '_1.png')

        def key():
            t.key(' ')
            t.run(150)
        key()
        p = empty()
        for i in range(4):
            self.box(p, 4 + i * 8, 20, 8, 40, i)
        for y, line in enumerate(self.TILE.split()):
            p[80 + y] = [int(c) for c in line for _ in (0, 1)] * 40
        self.diagonal(p, 320, 2)
        self.check('320 x 200', p, four)
        t.png(out + '_2.png')

        key()
        p = empty()
        self.box(p, 4, 20, 32, 40, 1)
        self.diagonal(p, 640, 1)
        self.check('640 x 200', p, four)

        key()
        self.check('page 0', empty(1), four)
        key()
        p = empty(2)
        self.box(p, 10, 50, 20, 100, 3)
        self.check('page 3', p, four)
        # Theodore cannot show the overlay modes.
        key()
        key()
        t.key(' ')
        t.run(200)
        assert t.pixel(-4, 100) == CYAN and t.pixel(160, 190) == CYAN, 'still running'


# --- examples/banks.c -------------------------------------------------------------------
class Banks:
    def __init__(self, t):
        self.t = t

    def play(self):
        t = self.t
        for _ in range(100):            # the pictures are ready when the screen is blue
            t.run(20)
            if all(t.pixel(x, y) == BLUE for x in range(0, 320, 9) for y in range(0, 200, 9)):
                break
        else:
            raise AssertionError('the pictures were not finished')
        for n, color in enumerate(((255, 0, 0), (0, 255, 0), (255, 255, 0), BLUE)):
            t.key(' ')
            t.run(30)
            for y in range(0, 105):
                for x in range(320):
                    inside = 40 + n * 40 <= x < 120 + n * 40 and 40 <= y < 100
                    assert t.pixel(x, y) == (color if inside else (0, 0, 0)), 'picture %d: %d, %d' % (n, x, y)
            assert t.pixel(160, 110) == t.pixel(0, 199) == t.pixel(280, 199) == (255, 255, 255), 'lines'
        t.key(' ')
        t.run(100)


# --- examples/pen.c ---------------------------------------------------------------------
class Pen:
    RED, GREEN, WHITE, BLACK = (255, 0, 0), (0, 255, 0), (255, 255, 255), (0, 0, 0)

    def __init__(self, t):
        self.t = t

    def press(self, x, y):
        for pressed in False, True, False:
            self.t.pen = (x, y, pressed)
            self.t.run(20)

    def play(self):
        t = self.t
        points = []

        def check(door):
            for y in range(200):
                for x in range(320):
                    color = (door if 200 <= x < 264 and 40 <= y < 160 else
                             BLUE if 64 <= x < 104 and 80 <= y < 120 else
                             self.BLACK if (x, y) in points else self.WHITE)
                    assert t.pixel(x, y) == color, 'pen: %d, %d: %s' % (x, y, t.pixel(x, y))

        check(self.RED)
        for n, (x, y) in enumerate(((64, 80), (103, 119), (80, 100))):      # the lever and its corners
            self.press(x, y)
            check(self.RED if n & 1 else self.GREEN)
        for x, y in (0, 0), (319, 199), (63, 80), (104, 119), (150, 20):
            self.press(x, y)
            points.append((x, y))
        for x, y in (-3, 100), (100, 202), (322, 100), (100, -3):           # outside of the screen
            self.press(x, y)
        t.pen = (300, 100, False)       # not pressed
        t.run(20)
        check(self.GREEN)
        t.pen = None
        t.key(' ')
        t.run(100)


# --- examples/mouse.c -------------------------------------------------------------------
MOUSE = 'MO6', 'PC128', 'TO8', 'TO8D', 'TO9+'
ARROW = 0x80, 0xc0, 0xe0, 0xf0, 0xf8, 0xfc, 0xfe, 0xf8, 0xd8, 0x8c, 0x0c, 0x06


class Mouse:
    def __init__(self, t):
        self.t = t

    def play(self):
        t = self.t
        door = [(0, 255, 0), (255, 0, 0)]
        t.pen = (10, 10, False)
        t.run(50)
        for mx, my in (64, 80), (103, 119), (104, 100), (63, 100), (237, 77), (0, 0), (315, 195):
            t.pen = (mx, my, False)
            t.run(30)
            t.pen = (mx, my, True)
            t.run(30)
            if 64 <= mx < 104 and 80 <= my < 120:
                door.reverse()
            for y in range(200):
                for x in range(320):
                    color = (door[1] if 200 <= x < 264 and 40 <= y < 160 else
                             BLUE if 64 <= x < 104 and 80 <= y < 120 else (255, 255, 255))
                    if 0 <= x - mx < 8 and 0 <= y - my < 12 and ARROW[y - my] << (x - mx) & 0x80:
                        color = (0, 0, 0)
                    assert t.pixel(x, y) == color, 'mouse at %d, %d: %d, %d: %s' % (mx, my, x, y, t.pixel(x, y))
        t.pen = None
        t.key(' ')
        t.run(100)


# --- test/soundtest.c, examples/sound.c ---------------------------------------------------
RATE = 22050


def levels(t):
    """The samples of the emulator as levels of the DAC."""
    return [round((s + 32768) * 63 / 65535) for s in t.sound]


def strength(data, hz):
    c = sum((v - 31) * cmath.exp(-2j * cmath.pi * hz * i / RATE) for i, v in enumerate(data))
    return abs(c) / len(data)


class Sound:
    def __init__(self, t):
        self.t = t

    def play(self):
        t = self.t
        # The key makes a sound, too: the program starts to play while it is still held down.
        t.sound.clear()
        t.key(' ', 2)
        t.run(60)
        data = levels(t)
        steps = [v for i, v in enumerate(data) if i == 0 or v != data[i - 1]]
        assert any(steps[i:i + 64] == list(range(64)) for i in range(len(steps))), 'ramp: %s' % steps[-70:]
        end = max(i for i, v in enumerate(data) if v == 63)
        start = max(i for i, v in enumerate(data) if v == 1 and i < end)
        length = (end - start) / RATE * 1000        # 992 samples of 123 cycles are 122 ms
        assert 119 < length < 125, 'ramp: %.1f ms' % length

        t.sound.clear()
        t.key(' ', 2)
        t.run(60)
        data = levels(t)
        rising = [i for i in range(1, len(data)) if data[i] == 21 and data[i - 1] == 0]
        hz = (len(rising) - 1) / (rising[-1] - rising[0]) * RATE
        assert 437 < hz < 443 and 216 <= len(rising) <= 222, 'tone: %.1f Hz, %d periods' % (hz, len(rising))

        t.sound.clear()
        t.key(' ', 2)
        t.run(60)
        data = levels(t)
        used = [i for i, v in enumerate(data) if v == 63]
        data = data[used[0]:used[-1] + 1]
        assert set(data) == {0, 21, 42, 63}, 'chord: %s' % sorted(set(data))
        assert 0.47 < len(data) / RATE < 0.51, 'chord: %.3f s' % (len(data) / RATE)
        for hz in 262, 1000, 784:
            assert strength(data, hz) > 4, 'chord: %d Hz %.1f' % (hz, strength(data, hz))
        for hz in 220, 330, 440, 660, 880:
            assert strength(data, hz) < 1, 'chord: %d Hz %.1f' % (hz, strength(data, hz))
        t.key(' ')
        t.run(50)


# --- examples/picture.c -------------------------------------------------------------------
def read_png(path):
    """Only files written by motopic -o."""
    data, pos, packed = open(path, 'rb').read(), 8, b''
    while pos < len(data):
        n, name = struct.unpack_from('>I4s', data, pos)
        if name == b'IHDR':
            width, height = struct.unpack_from('>II', data, pos + 8)
        elif name == b'IDAT':
            packed += data[pos + 8:pos + 8 + n]
        pos += n + 12
    raw, line = zlib.decompress(packed), 3 * width + 1
    return [[tuple(raw[y * line + 1 + 3 * x:][:3]) for x in range(width)] for y in range(height)]


class Picture:
    """The screen has to be the same as the previews."""

    def __init__(self, t, directory):
        self.t = t
        self.picture, self.part = (read_png(os.path.join(directory, n)) for n in ('picture.png', 'part.png'))

    def check(self, name, want):
        raw = {}
        for y in range(200):
            for x in range(320):
                r, g, b = want[y][x]
                if (r, g, b) == (239, 147, 0) and self.t.model not in ('MO5', 'TO7/70'):
                    g = 203     # orange differs between the computers
                color = r << 8 & 0xf800 | g << 3 & 0x7e0 | b >> 3
                got = Graphics.raw(self.t, x, y)
                assert got == color, '%s: %d, %d: %04x instead of %04x' % (name, x, y, got, color)
                raw[color] = 1
        assert len(raw) >= 8, '%s: only %d colors' % (name, len(raw))

    def play(self, out):
        t = self.t
        t.run(400)
        self.check('picture', self.picture)
        t.png(out + '_1.png')
        t.key(' ')
        t.run(300)
        want = [list(row) for row in self.picture]
        for y, row in enumerate(self.part):
            want[48 + y][64:64 + len(row)] = row
        self.check('part', want)
        t.png(out + '_2.png')
        t.key(' ')
        t.run(200)


# --- examples/disk.c, test/disktest.c ---------------------------------------------------
FILES = {'LONG.DAT': 5000, 'BLOCK.DAT': 2040, 'A.B': 255, 'NAME': 256, 'EMPTY.DAT': 0}


def content(name, side=0):
    return bytes((i * 7 + (i >> 8) * 13 + len(name) + 100 * side) & 255 for i in range(FILES[name]))


def disk(out):
    """An image with the files on the first side, and another LONG.DAT on the second one."""
    args = []
    for side in 0, 1:
        for name in FILES if side == 0 else ['LONG.DAT']:
            path = '%s_%d_%s' % (out, side, name)
            with open(path, 'wb') as f:
                f.write(content(name, side))
            args.append(name + '=' + native(path))
        args += ['-1'] * (side == 0)
    tool = os.path.join(HERE, '..', 'bin', 'motodisk')
    subprocess.run([tool + '.exe' if os.path.exists(tool + '.exe') else tool, native(out + '.fd')] + args, check=True)


def disk_lines(controller):
    def line(name, error, data):
        a, b = 1, 0
        for c in data:
            a = a + c & 0xffff
            b = (b << 1 & 0xffff | b >> 15) ^ a
        return '%s %d %d %d' % (name, error, len(data), b)
    if not controller:
        return [line(n, 255, b'') for n in ('LONG.DAT', 'BLOCK.DAT', 'a.b', 'NAME', 'EMPTY.DAT', 'MISSING.DAT', 'LONG.DAT',
                                            'LONG.DAT', 'PART', 'LONG.DAT')] + ['SECTOR 1', 'OK']
    long = content('LONG.DAT')
    return [line('LONG.DAT', 0, long), line('BLOCK.DAT', 0, content('BLOCK.DAT')), line('a.b', 0, content('A.B')),
            line('NAME', 0, content('NAME')), line('EMPTY.DAT', 0, b''), line('MISSING.DAT', 254, b''),
            line('LONG.DAT', 0, long), line('LONG.DAT', 0, long), line('PART', 0, long[:300]),
            line('LONG.DAT', 0, content('LONG.DAT', 1)), 'SECTOR 1', 'OK']


# --- one computer, one program -----------------------------------------------------
def run(model, program, out):
    medium = out + os.path.splitext(program)[1]
    shutil.copy(program, medium)        # the emulator opens cassettes for writing
    cassette = program.endswith('.k7')
    t = Thomson(model, medium)
    try:
        t.run(500)
        if BASIC[model]:
            t.key(BASIC[model])
            t.run(400)
        if cassette:
            # BASIC of the TO8 and TO9 has already read a part of the cassette.
            t.insert(medium)
            t.type('LOADM\n')
            t.run(max(900, os.path.getsize(medium) // 3))
        if 'picture' in program:
            shutil.copy(os.path.splitext(program)[0] + '.fd', out + '.fd')
            t.insert(out + '.fd')
        if 'disk' in program:
            if 'disktest' in program:
                disk(out)
            else:
                shutil.copy(os.path.join(os.path.dirname(program), 'disk.fd'), out + '.fd')
            t.insert(out + '.fd')
        text, note = Text(), ''
        for name in ('ED', 'TOTO'):     # start it twice
            if cassette:
                t.type('EXEC\n')
            t.run(200)
            if 'hello' in program:
                # Depending on the computer, keys make the same sound as the beep: count both.
                sounds = []
                for keys, frames in ((name[:-1], 50), (name[-1], 50), ('\n', 200)):
                    t.sound.clear()
                    t.type(keys)
                    t.run(frames)
                    sounds.append(sum(a != b for a, b in zip(t.sound, t.sound[1:])))
                assert 14 <= sounds[2] - sounds[1] <= 20, 'no beep: %s' % sounds
                text.check(t, ['HELLO FROM DEVKITMOTO', 'YOUR NAME? ' + name,
                               'HELLO %s, 6809 * 2 = 13618' % name] + ['OK'] * cassette)
            elif 'disk' in program:
                t.run(200)
                if 'disktest' in program:
                    lines = disk_lines(model != 'TO7/70')
                elif model == 'TO7/70':
                    lines = ['NO DISK CONTROLLER', 'OK']
                else:
                    lines = open(os.path.join(HERE, '..', 'examples', 'disk.txt')).read().splitlines() + ['OK']
                text.check(t, lines)
            elif 'banktest' in program:
                count = 28 if '/to8/' in program.replace('\\', '/') else 5 if model.startswith('TO') else 0
                t.run(200 + 60 * count)
                text.check(t, ['BANKS %d' % count, 'CONTENT 0', 'SIZES 0',
                               'LIMITS 11100000' if count else 'LIMITS 00000000', 'OK'])
            elif 'pen' in os.path.basename(program):
                Pen(t).play()
                text.check(t, ['OK'])
            elif 'mousetest' in program:
                if model not in MOUSE:
                    text.check(t, ['MOUSE 0 0', 'OK'])
                else:
                    t.pen = (123, 45, True)
                    t.run(20)
                    t.key(' ')
                    t.run(60)
                    t.pen = None
                    text.check(t, ['MOUSE 0 1', '1 123 45 3', '0 0', 'OK'])
            elif 'mouse' in program:
                if model in MOUSE:
                    Mouse(t).play()
                    text.check(t, ['OK'])
                else:
                    text.check(t, ['NO MOUSE ON THIS COMPUTER', 'OK'])
            elif 'picture' in program:
                if model == 'TO7/70':
                    text.check(t, ['NO DISK CONTROLLER', 'OK'])
                else:
                    Picture(t, os.path.dirname(program)).play(out)
                    text.check(t, ['OK'])
            elif 'soundtest' in program:
                Sound(t).play()
                text.check(t, ['DAC 1', 'DAC 1', 'OK'])
            elif 'sound' in program:
                t.run(500)
                text.check(t, ['MUSIC', 'DOOR', 'OK'])
            elif 'banks' in program:
                if model.startswith('TO'):
                    Banks(t).play()
                    text.check(t, ['OK'])
                else:
                    text.check(t, ['0 RAM BANKS, 4 ARE NEEDED', 'OK'])
            elif 'modes' in program:
                Modes(t).play(out)
                text.check(t, ['OK'])
            elif 'game' in program:
                note = Game(t).play()
                t.png(out + '.png')
                t.key(' ')
                t.run(200)
                assert t.pixel(-4, 100) == CYAN and t.pixel(160, 190) == CYAN, 'still running'
                if cassette:
                    text.check(t, ['OK'])
            else:
                graphics = Graphics(t)
                balls, bad = set(), 0
                for _ in range(10):     # start with a picture that is complete
                    t.run(1)
                    try:
                        graphics.ball(t)
                        break
                    except AssertionError:
                        pass
                for _ in range(100):
                    t.run(1)
                    try:
                        balls.add(graphics.ball(t))
                    except AssertionError as e:
                        bad += 1
                        error = e
                # Theodore 3.2 has no blanking register on the TO7/70: the ball is not synchronized.
                assert bad <= (30 if model == 'TO7/70' else 0), '%d of 100 frames, the last: %s' % (bad, error)
                assert len(balls) >= 20, 'only %d positions' % len(balls)
                t.png(out + '.png')
                t.key(' ')
                t.run(200)
                assert t.pixel(-4, 100) == CYAN and t.pixel(160, 102) == CYAN, 'still running'
                if cassette:
                    text.check(t, ['OK'])
            if not cassette:
                break
        if 'graphics' in program and bad:
            note = '%d of 100 frames incomplete' % bad
        return 'passed' + (', ' + note if note else '')
    except AssertionError as e:
        return 'FAILED: %s' % e
    finally:
        t.png(out + '_end.png')


def main(directory):
    os.makedirs(os.path.join(BUILD, 'emu'), exist_ok=True)
    jobs = [(m, 'to770' if m.startswith('TO') else 'mo5', p + '.k7') for m in MODELS for p in PROGRAMS]
    jobs += [('TO7/70', 'to770', p + '.rom') for p in PROGRAMS]
    jobs += [(m, 'to8', p + '.k7') for m in TO8 for p in PROGRAMS + MORE]
    jobs += [(m, 'to770' if m.startswith('TO') else 'mo5', p + '.k7') for m in MODELS for p in MORE[1:]]
    jobs.sort(key=lambda j: (PROGRAMS + MORE).index(j[2].split('.')[0]), reverse=True)     # the slowest first

    def job(j):
        model, sub, program = j
        out = os.path.join(BUILD, 'emu', model.replace('/', '').replace('+', 'P') + '_' + sub + '_' + program.replace('.', '_'))
        # one process each, as the core has global variables
        o = subprocess.run([sys.executable, os.path.abspath(__file__), '--run', model,
                            os.path.join(directory, sub, program), out],
                           stdout=subprocess.PIPE, stderr=subprocess.STDOUT, encoding='utf-8').stdout
        return '%-7s %-5s %-13s %s' % (model, sub, program, o.strip())

    with ThreadPoolExecutor(max(1, (os.cpu_count() or 2) // 2)) as pool:
        results = list(pool.map(job, jobs))
    print('\n'.join(sorted(results)))
    failed = sum('passed' not in r for r in results)
    print('%d of %d passed' % (len(results) - failed, len(results)))
    return failed != 0


if __name__ == '__main__':
    if sys.argv[1:2] == ['--run']:
        print(run(*sys.argv[2:]))
    else:
        sys.exit(main(os.path.abspath(sys.argv[1]) if sys.argv[1:] else BUILD))
