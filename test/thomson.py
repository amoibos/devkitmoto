"""A Thomson computer without a window: runs the libretro core Theodore.

The environment variable THEODORE is the path of the core (theodore_libretro.dll or .so).
"""
import ctypes as C
import os
import struct
import subprocess
import sys
import zlib

WIDTH, HEIGHT = 672, 432    # 320 x 200, doubled, with a border of 16
MODELS = ('MO5', 'MO6', 'PC128', 'TO7/70', 'TO8', 'TO8D', 'TO9', 'TO9+')
# Key to enter BASIC 1.0 from the start menu
BASIC = {'MO5': '', 'MO6': '2', 'PC128': '2', 'TO7/70': '1', 'TO8': 'C', 'TO8D': 'C', 'TO9': 'E', 'TO9+': 'C'}

# Buttons of the core
JOYSTICK = {0: 'fire', 4: 'up', 5: 'down', 6: 'left', 7: 'right'}
CURSOR = {'up': 273, 'down': 274, 'right': 275, 'left': 276}


def native(path):
    """The core is a Windows program, even if Python is one of MSYS2."""
    path = os.path.abspath(path)
    if sys.platform == 'cygwin':
        path = subprocess.check_output(['cygpath', '-m', path], encoding='utf-8').strip()
    return path


class Variable(C.Structure):
    _fields_ = [('key', C.c_char_p), ('value', C.c_char_p)]


class GameInfo(C.Structure):
    _fields_ = [('path', C.c_char_p), ('data', C.c_void_p), ('size', C.c_size_t), ('meta', C.c_char_p)]


KEYBOARD = C.CFUNCTYPE(None, C.c_bool, C.c_uint, C.c_uint32, C.c_uint16)


class Thomson:
    """Only one per process: the core has global variables."""

    def __init__(self, model, media=None):
        assert model in MODELS
        self.model, self.frame, self.border, self.keyboard = model, b'', None, None
        self.joysticks = [set(), set()]     # e.g. t.joysticks[0] = {'left', 'fire'}
        self.pen = None     # position of the light pen on the screen and button: (x, y, pressed)
        self.sound = []     # samples, 22050 per second
        self.options = {b'theodore_rom': model.encode(), b'theodore_autorun': b'disabled',
                        b'theodore_autostart_use_game_hash': b'disabled',
                        b'theodore_floppy_write_protect': b'enabled', b'theodore_tape_write_protect': b'enabled',
                        b'theodore_printer_emulation': b'disabled', b'theodore_vkb_transparency': b'0%'}
        core = self.core = C.CDLL(os.environ['THEODORE'])
        self.callbacks = [
            ('retro_set_environment', C.CFUNCTYPE(C.c_bool, C.c_uint, C.c_void_p)(self._environment)),
            ('retro_set_video_refresh', C.CFUNCTYPE(None, C.c_void_p, C.c_uint, C.c_uint, C.c_size_t)(self._video)),
            ('retro_set_audio_sample', C.CFUNCTYPE(None, C.c_int16, C.c_int16)(lambda l, r: None)),
            ('retro_set_audio_sample_batch', C.CFUNCTYPE(C.c_size_t, C.c_void_p, C.c_size_t)(self._audio)),
            ('retro_set_input_poll', C.CFUNCTYPE(None)(lambda: None)),
            ('retro_set_input_state', C.CFUNCTYPE(C.c_int16, C.c_uint, C.c_uint, C.c_uint, C.c_uint)(self._input))]
        for name, function in self.callbacks:
            getattr(core, name)(function)
        core.retro_init()
        core.retro_load_game.restype = C.c_bool
        self.insert(media)
        core.retro_reset()

    def insert(self, media):
        """Insert a cassette (.k7) or cartridge (.rom)."""
        info = GameInfo(native(media).encode(), None, 0, None) if media else None
        assert self.core.retro_load_game(C.byref(info) if info else None), 'cannot load %s' % media

    def _environment(self, command, data):
        if command == 15:       # get variable
            variable = C.cast(data, C.POINTER(Variable))[0]
            if variable.key in self.options:
                C.cast(data, C.POINTER(Variable))[0].value = self.options[variable.key]
                return True
        elif command == 12:     # keyboard callback
            self.keyboard = KEYBOARD(C.cast(data, C.POINTER(C.c_void_p))[0])
            return True
        elif command == 10:     # pixel format RGB565
            return True
        return False

    def _audio(self, data, count):
        self.sound += (C.c_int16 * (2 * count)).from_address(data)[::2]
        return count

    def _input(self, port, device, index, button):
        if device == 6 and port == 2:   # pointer: x, y, pressed
            if button == 2:
                return bool(self.pen and self.pen[2])
            # The core scales it to the picture including the border.
            position = 2 * self.pen[button] + 16 if self.pen else 0
            size = (WIDTH, HEIGHT)[button]
            return -(-position * 0xffff // size) - 0x7fff
        # The virtual keyboard uses other buttons.
        return device == 1 and port < 2 and JOYSTICK.get(button) in self.joysticks[port]

    def _video(self, data, width, height, pitch):
        assert (width, height, pitch) == (WIDTH, HEIGHT, 2 * WIDTH)
        self.data = data

    def run(self, frames):
        for _ in range(frames):
            self.core.retro_run()
        self.frame = C.string_at(self.data, 2 * WIDTH * HEIGHT)

    def key(self, char, hold=5):
        """Press a letter without shift, a digit using shift, space, return or a cursor key (e.g. 'left')."""
        # The core maps the positions of an English keyboard, Thomson has a French one.
        if char in CURSOR:
            return self.press(CURSOR[char], hold)
        code = char.lower() if self.model == 'PC128' else char.lower().translate(
            str.maketrans('aqzwm', 'qawz;'))
        # The start menus also accept the digits without shift.
        self.press(ord(code), hold)

    def press(self, code, hold):
        self.keyboard(True, code, 0, 0)
        self.run(hold)
        self.keyboard(False, code, 0, 0)
        self.run(hold)

    def type(self, text):
        for char in text:
            self.key('\r' if char == '\n' else char)

    def pixel(self, x, y):
        """Color as (r, g, b), 0 to 255. Outside of 320 x 200: the border."""
        v, = struct.unpack_from('=H', self.frame, 2 * ((16 + 2 * y) * WIDTH + 16 + 2 * x))
        return (v >> 11) * 255 // 31, (v >> 5 & 63) * 255 // 63, (v & 31) * 255 // 31

    def png(self, path):
        rows = b''
        for y in range(0, HEIGHT, 2):
            rows += b'\0' + b''.join(bytes(self.pixel(x, y // 2 - 8)) for x in range(-8, WIDTH // 2 - 8))
        chunks = ((b'IHDR', struct.pack('>IIBBBBB', WIDTH // 2, HEIGHT // 2, 8, 2, 0, 0, 0)),
                  (b'IDAT', zlib.compress(rows)), (b'IEND', b''))
        with open(path, 'wb') as f:
            f.write(b'\x89PNG\r\n\x1a\n')
            for name, data in chunks:
                f.write(struct.pack('>I', len(data)) + name + data + struct.pack('>I', zlib.crc32(name + data)))