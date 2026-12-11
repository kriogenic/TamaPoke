#!/usr/bin/env python3
"""Sends the packed sprites to the board's SD over USB.

  python3 tools/send_sd.py                  # sends tools/sdcard/mons/*.bin
  python3 tools/send_sd.py --port /dev/cu.usbmodem101
  python3 tools/send_sd.py --ls             # lists what's on the SD
  python3 tools/send_sd.py --port P tools/sdcard/mons/m*.bin   # only those
  python3 tools/send_sd.py --dir voice/1a2b3c4d voices/*.wav    # to another folder (the voices: tools/voice.py)
"""
import argparse
import glob
import os
import sys
import time
import serial

def find_port():
    ports = glob.glob('/dev/cu.usbmodem*')
    if not ports:
        sys.exit("can't find the board (/dev/cu.usbmodem*)")
    return ports[0]

def wait_line(ser, expect, timeout=10):
    end = time.time() + timeout
    while time.time() < end:
        line = ser.readline().decode(errors='replace').strip()
        if not line:
            continue
        print(f"  board: {line}")
        if line == expect:
            return True
        if line == 'ERR':
            return False
    return False

def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--port')
    ap.add_argument('--ls', action='store_true')
    ap.add_argument('--dir', default='mons', help='SD folder: mons (default) or voice/<friend>')
    ap.add_argument('files', nargs='*', help='only these .bin (by default, all of tools/sdcard/mons)')
    args = ap.parse_args()
    d = args.dir.strip('/')
    # before opening the port: without files it's only valid for mons (the usual sprites); with --dir
    # voice/<friend> and without *.wav the 290 MB of sprites were uploaded to that folder
    if not args.ls and not args.files and d != 'mons':
        sys.exit(f"--dir {d}: say which files to upload (for example voices/*.wav)")

    port = args.port or find_port()
    print(f"port {port}")
    ser = serial.Serial(port, 115200, timeout=1)
    time.sleep(1.5)
    ser.reset_input_buffer()

    if args.ls:
        ser.write(b'LS\n' if d == 'mons' else f'LS /{d}\n'.encode())
        wait_line(ser, 'DONE', 5)
        return

    files = sorted(args.files) or sorted(glob.glob(os.path.join(os.path.dirname(__file__), 'sdcard', 'mons', '*.bin')))
    if not files:
        sys.exit("no .bin files; run tools/pack_pmd.py first")

    fallos = 0
    for path in files:
        size = os.path.getsize(path)
        name = f"{d}/{os.path.basename(path)}"
        print(f"-> {name} ({size/1024:.0f} KB)")
        ser.write(f"PUT {name} {size}\n".encode())
        if not wait_line(ser, 'OK', 5):
            print("   the board didn't accept the PUT, moving on to the next one")
            fallos += 1
            continue
        t0 = time.time()
        ok = True
        with open(path, 'rb') as f:
            while chunk := f.read(2048):
                ser.write(chunk)
                # wait for the block's '#' ack
                ack = ''
                while ack not in ('#', 'ERR'):
                    ack = ser.readline().decode(errors='replace').strip()
                    if ack == '':
                        ok = False
                        break
                if not ok or ack == 'ERR':
                    ok = False
                    break
        if ok and wait_line(ser, 'DONE', 30):
            kbs = size / 1024 / max(0.01, time.time() - t0)
            print(f"   ok ({kbs:.0f} KB/s)")
        else:
            print("   transfer failed")
            fallos += 1
    if fallos:
        sys.exit(f"{fallos} of {len(files)} were not uploaded")
    print("done")

if __name__ == '__main__':
    main()
