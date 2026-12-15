"""Test the public Android HUD through touches on the private 1600x720 Campus AVD.
Start at the garage. Select the Roadster for flight, either vehicle for boost.
Run from the game root with Python 3.11+ and Pillow, after installing the x64 release.
"""
import argparse
import os
from pathlib import Path
import subprocess
import time

from PIL import Image
os.environ['HORIZON_RELEASE'] = '1'
import avdtest as avd


def gauge(name):
    avd.capture(name)
    with Image.open(Path('QA') / f'phone-{name}.png') as image:
        if image.size != (1600, 720):
            raise RuntimeError(f'Expected 1600x720, got {image.size}')
        # Count illuminated pixels in the actual bar, including the full-tank color.
        bright = sum(image.getpixel((x, 648))[1] > 190 for x in range(681, 919))
    print(f'{name} gauge {bright}/238 pixels', flush=True)
    return bright


def hold(x, y, ms, shots):
    start = time.monotonic()
    proc = subprocess.Popen([avd.adb, '-s', avd.device, 'shell', 'input', 'swipe',
                             str(x), str(y), str(x), str(y), str(ms)])
    values = []
    try:
        for t, name in shots:
            time.sleep(max(0, start + t - time.monotonic()))
            values.append(gauge(name))
    finally:
        if proc.wait(timeout=15) != 0:
            raise RuntimeError('Android swipe failed')
    return values


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('action', choices=('flight', 'boost'))
    action = parser.parse_args().action
    if 'Campus' not in avd.run('emu', 'avd', 'name').splitlines():
        raise RuntimeError('Wrong emulator')
    focus = next(line for line in avd.shell('dumpsys', 'window').splitlines() if 'mCurrentFocus=' in line)
    if avd.app not in focus:
        raise RuntimeError('Open the Horizon release garage first')
    avd.capture(action + 'garage')
    avd.shell('input', 'tap', 386, 612)
    time.sleep(1.75)
    if gauge(action + 'empty') > 2:
        raise RuntimeError('Expected an empty tank')
    first, middle, full = hold(1442, 577, 9700, [(s, action + str(s)) for s in (3, 6, 9)])
    if not (10 < first < middle <= full and full >= 237):
        raise RuntimeError('Gas alone did not fill the gauge')
    if action == 'flight':
        avd.shell('input', 'tap', 1464, 409)
        time.sleep(.85)
        if gauge(action + 'active') > 2:
            raise RuntimeError('Flight did not use the tank')
        time.sleep(3)
        avd.capture(action + 'landed')
    else:
        used, = hold(1310, 447, 1750, [(1.05, action + 'active')])
        if not (0 < used < full - 5):
            raise RuntimeError('Boost did not consume nitro')
    print(f'PASS {action} from an empty tank')


if __name__ == '__main__':
    main()
