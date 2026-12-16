"""Read one Russian utterance on stdin, return PCM16 for the cube."""
import audioop
import subprocess
import sys
import tempfile
import wave
from pathlib import Path

def render(text):
    with tempfile.TemporaryDirectory() as tmp:
        dst=Path(tmp)/'voice.wav'
        subprocess.run(['./maxim-native','speak','--jobs','1','-o',str(dst),'-'],
                       cwd='native',env={'LANG':'C.UTF-8'},input=text,
                       timeout=7,check=True,stdout=subprocess.DEVNULL,stderr=subprocess.DEVNULL)
        with wave.open(str(dst),'rb') as wav:
            if wav.getparams()[:3]!=(1,2,22050) or not 2205<=wav.getnframes()<=22050*15:
                raise ValueError('Invalid native speech format or length')
            pcm=wav.readframes(wav.getnframes())
        if audioop.max(pcm,2)<100:
            raise ValueError('Empty speech')
        return audioop.ratecv(pcm,2,1,22050,16000,None)[0]

if __name__=='__main__':
    sys.stdout.buffer.write(render(sys.stdin.buffer.read()))
