"""Drive a running restored game through LOSTTOMB_DIAGNOSTIC_CONTROL.

    python -I tools/diagnostic_control.py start DIR [NAME=VALUE ...]
        Launches build/bootstrap-vs2022-win32/Release/LostTomb.exe from the
        game directory with the control file DIR/control.txt and the log
        DIR/game.log. Extra NAME=VALUE pairs become LOSTTOMB_DIAGNOSTIC_NAME
        variables (WINDOW=1 starts the first mission in the city,
        LOAD=path loads a saved game, LIVE=1 leaves the real mouse and
        keyboard to the player while the control file keeps observing).
    python -I tools/diagnostic_control.py send DIR COMMAND [COMMAND ...]
        Appends the commands and waits until the game has done them.
        click X Y   expands to a left press, two frames, release.
        rclick X Y  the same with the right button.
    python -I tools/diagnostic_control.py shot DIR NAME [X0,Y0,X1,Y1]
        Captures DIR/NAME.bmp and writes DIR/NAME.png (optionally cropped).

Commands the game reads: mouse X Y B, tool N, key VK, char TEXT, wait N,
capture PATH, state PATH, walkers PATH, poke ADDRESS [VALUE],
dump ADDRESS SIZE PATH, quit. Diagnostics only; the game window is never
driven through the operating system's input.
"""
import os
import struct
import subprocess
import sys
import time
import zlib

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
EXE = os.environ.get('LOSTTOMB_EXE') or os.path.join(
    ROOT, 'build', 'bootstrap-vs2022-win32', 'Release', 'LostTomb.exe')
GAME = r'C:\Program Files (x86)\GOG.com\Pharaoh'


def paths(directory):
    directory = os.path.abspath(directory)
    return directory, os.path.join(directory, 'control.txt')


def post_skip_click(pid):
    """Post a left click to the game's own windows to skip intro videos.

    The video loop does not read the control file, so it is ended the way a
    player would end it. Messages go to the process windows only; the real
    pointer and keyboard are not used."""
    import ctypes
    from ctypes import wintypes
    user32 = ctypes.WinDLL('user32')
    windows = []
    callback_type = ctypes.WINFUNCTYPE(wintypes.BOOL, wintypes.HWND, wintypes.LPARAM)

    def collect(window, _):
        owner = wintypes.DWORD()
        user32.GetWindowThreadProcessId(window, ctypes.byref(owner))
        if owner.value == pid and user32.IsWindowVisible(window):
            windows.append(window)
        return True
    user32.EnumWindows(callback_type(collect), 0)
    user32.PostMessageW.argtypes = (wintypes.HWND, wintypes.UINT,
                                    wintypes.WPARAM, wintypes.LPARAM)
    for window in windows:
        user32.PostMessageW(window, 0x0201, 1, 0)  # WM_LBUTTONDOWN
        user32.PostMessageW(window, 0x0202, 0, 0)  # WM_LBUTTONUP


def start(directory, pairs):
    directory, control = paths(directory)
    os.makedirs(directory, exist_ok=True)
    open(control, 'wb').close()
    for stale in (control + '.ack', os.path.join(directory, 'game.log')):
        if os.path.exists(stale):
            os.remove(stale)
    env = dict(os.environ)
    env['LOSTTOMB_DIAGNOSTIC_CONTROL'] = control
    env['LOSTTOMB_DIAGNOSTIC_LOG'] = os.path.join(directory, 'game.log')
    for pair in pairs:
        name, _, value = pair.partition('=')
        env['LOSTTOMB_DIAGNOSTIC_' + name] = value
    process = subprocess.Popen([EXE], cwd=GAME, env=env,
                               creationflags=getattr(subprocess, 'DETACHED_PROCESS', 0))
    with open(os.path.join(directory, 'pid'), 'w') as out:
        out.write(str(process.pid))
    deadline = time.time() + 60
    next_skip = time.time() + 3
    while not os.path.exists(control + '.ack'):
        if process.poll() is not None or time.time() > deadline:
            sys.exit('game did not start (exit %s)' % process.poll())
        if time.time() >= next_skip:
            post_skip_click(process.pid)
            next_skip = time.time() + 2
        time.sleep(0.2)
    print('started pid', process.pid)


def expand(command):
    word, _, rest = command.partition(' ')
    if word in ('click', 'rclick'):
        bit = 1 if word == 'click' else 2
        x, y = rest.split()
        return ['mouse %s %s 0' % (x, y), 'wait 2', 'mouse %s %s %d' % (x, y, bit),
                'wait 3', 'mouse %s %s 0' % (x, y), 'wait 3']
    return [command]


def done_count(control):
    try:
        with open(control + '.ack') as ack:
            return int(ack.read().strip() or 0)
    except (OSError, ValueError):
        return -1


def send(directory, commands, timeout=120):
    directory, control = paths(directory)
    lines = [line for command in commands for line in expand(command)]
    deadline = time.time() + timeout
    while True:
        try:
            with open(control) as existing:
                total = sum(1 for line in existing
                            if line.strip() and not line.startswith('#'))
            with open(control, 'a', newline='\n') as out:
                for line in lines:
                    out.write(line + '\n')
            break
        except PermissionError:
            if time.time() > deadline:
                sys.exit('timeout opening diagnostic control file')
            time.sleep(0.01)
    target = total + len(lines)
    while done_count(control) < target:
        if time.time() > deadline:
            sys.exit('timeout: %d of %d done' % (done_count(control), target))
        time.sleep(0.05)


def bmp_to_png(source, target, crop=None):
    data = open(source, 'rb').read()
    offset, = struct.unpack_from('<I', data, 10)
    width, height = struct.unpack_from('<ii', data, 18)
    bits, = struct.unpack_from('<H', data, 28)
    step = bits // 8
    stride = (width * step + 3) & ~3
    x0, y0, x1, y1 = crop or (0, 0, width, abs(height))
    rows = []
    for y in range(y0, y1):
        row_index = y if height < 0 else abs(height) - 1 - y
        start = offset + row_index * stride
        row = bytearray(b'\0')
        for x in range(x0, x1):
            b, g, r = data[start + x * step:start + x * step + 3]
            row += bytes((r, g, b))
        rows.append(bytes(row))
    raw = b''.join(rows)

    def chunk(kind, body):
        return (struct.pack('>I', len(body)) + kind + body +
                struct.pack('>I', zlib.crc32(kind + body) & 0xffffffff))
    png = (b'\x89PNG\r\n\x1a\n' +
           chunk(b'IHDR', struct.pack('>IIBBBBB', x1 - x0, y1 - y0, 8, 2, 0, 0, 0)) +
           chunk(b'IDAT', zlib.compress(raw, 6)) + chunk(b'IEND', b''))
    open(target, 'wb').write(png)


def main(argv):
    if len(argv) < 3:
        sys.exit(__doc__)
    action, directory = argv[1], argv[2]
    if action == 'start':
        start(directory, argv[3:])
    elif action == 'send':
        send(directory, argv[3:])
    elif action == 'shot':
        directory = os.path.abspath(directory)
        bmp = os.path.join(directory, argv[3] + '.bmp')
        send(directory, ['capture ' + bmp])
        crop = tuple(int(v) for v in argv[4].split(',')) if len(argv) > 4 else None
        bmp_to_png(bmp, os.path.join(directory, argv[3] + '.png'), crop)
        print(os.path.join(directory, argv[3] + '.png'))
    else:
        sys.exit(__doc__)


if __name__ == '__main__':
    main(sys.argv)
