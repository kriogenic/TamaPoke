#!/usr/bin/env python3
"""Converts a friend's recordings (the phone's: m4a, mp3, wav...) into their mail voices.

  python3 tools/voice.py OUTPUT grab00 grab01 ... grab13
  python3 tools/voice.py OUTPUT --desde 7 grab07          # redo only 07

The recordings go in voice.h's order: 00-11 the postcard phrases, in the menu's order
(Hello!, Miss you!, Let's play!, See you tomorrow!, Good morning!, Sweet dreams!, Thank you!,
You can do it!, Happy birthday!, Had a great day!, Won at chess today!, My Pokemon evolved!),
12 a visit and 13 a gift. Leaves OUTPUT/00.wav ... 13.wav in WAV PCM 16 kHz mono 16 bits, without the
silence at the start and end, with the volume evened out and at most 10 s. Then they're uploaded to the
SD of whoever is going to hear them:

  python3 tools/send_sd.py --dir voice/<friend> OUTPUT/*.wav

<friend> = the first 8 hex of the player number of whoever recorded (MAIL INFO on the board that
receives them, in the friends list). Needs ffmpeg.
"""
import argparse
import os
import shutil
import subprocess
import sys

CLIPS = 14
# silence removed from both sides (reversing the audio) and volume evened out between phrases
FILTRO = ('silenceremove=start_periods=1:start_threshold=-45dB:start_silence=0.05,areverse,'
          'silenceremove=start_periods=1:start_threshold=-45dB:start_silence=0.1,areverse,'
          'loudnorm=I=-16:TP=-2:LRA=11')


def convertir(src, dst):
    subprocess.run(['ffmpeg', '-v', 'error', '-y', '-i', src, '-af', FILTRO, '-ac', '1', '-ar', '16000',
                    '-sample_fmt', 's16', '-t', '10', '-map_metadata', '-1', '-fflags', '+bitexact',
                    '-flags:a', '+bitexact', dst], check=True)


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument('salida')
    ap.add_argument('grabaciones', nargs='+')
    ap.add_argument('--desde', type=int, default=0, help='number of the first one (to redo only some) ("desde" = "from")')
    a = ap.parse_args(argv)
    if not shutil.which('ffmpeg'):
        sys.exit('ffmpeg is missing (brew install ffmpeg)')
    if a.desde < 0 or a.desde + len(a.grabaciones) > CLIPS:
        sys.exit(f'at most {CLIPS} recordings, from 00 to {CLIPS - 1:02d}')
    os.makedirs(a.salida, exist_ok=True)
    for i, src in enumerate(a.grabaciones, a.desde):
        dst = os.path.join(a.salida, f'{i:02d}.wav')
        # first to a temp file: if ffmpeg fails no broken NN.wav is left (which send_sd.py would upload), and
        # converting onto the same file doesn't truncate it before reading it
        tmp = os.path.join(a.salida, f'.{i:02d}.tmp.wav')
        try:
            convertir(src, tmp)
        except subprocess.CalledProcessError:
            if os.path.exists(tmp):
                os.remove(tmp)
            sys.exit(f'{i:02d}: ffmpeg could not handle {src}')
        seg = (os.path.getsize(tmp) - 44) / 32000
        if seg < 0.2:  # almost all was silence (or quieter than -45 dB): there's no voice to keep
            os.remove(tmp)
            sys.exit(f'{i:02d}: {os.path.basename(src)} has no voice (only silence); it has to be recorded again')
        os.replace(tmp, dst)
        print(f'{i:02d}.wav  {seg:.1f} s  <- {os.path.basename(src)}')


if __name__ == '__main__':
    main()
