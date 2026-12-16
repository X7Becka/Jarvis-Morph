"""JOP1: mono 16 kHz, 20 ms restricted-low-delay Opus, 24 kbps CBR."""
import ctypes as c
from pathlib import Path
import struct

SAMPLES=320
PACKET=60
# The restricted-low-delay CELT filter has 2.5 ms of lookahead.
DELAY=40
libpath=Path(__file__).parent/'opus-runtime/usr/lib/x86_64-linux-gnu/libopus.so.0'
if not libpath.exists():
    libpath=Path.home()/'.cache/jarvis/opus/usr/lib/x86_64-linux-gnu/libopus.so.0'
lib=c.CDLL(str(libpath.resolve()) if libpath.exists() else 'libopus.so.0')
I,P=c.c_int,c.c_void_p
def bind(name,params,result=I):
    fn=getattr(lib,'opus_'+name)
    fn.argtypes=params
    fn.restype=result
    return fn
enc_create=bind('encoder_create',[I,I,I,c.POINTER(I)],P)
dec_create=bind('decoder_create',[I,I,c.POINTER(I)],P)
ctl=bind('encoder_ctl',[P,I])
encode=bind('encode',[P,P,I,P,I])
decode=bind('decode',[P,P,I,P,I,I])
free_enc=bind('encoder_destroy',[P],None)
free_dec=bind('decoder_destroy',[P],None)
def packets(pcm,complexity=5):
    err=I()
    enc=enc_create(16000,1,2051,c.byref(err))
    if not enc:raise RuntimeError('Opus encoder')
    try:
        for param,value in ((4002,24000),(4006,0),(4010,complexity)):
            if ctl(enc,param,I(value)):raise RuntimeError('Opus ctl')
        out=c.create_string_buffer(PACKET)
        for pos in range(0,len(pcm)+DELAY*2,SAMPLES*2):
            chunk=pcm[pos:pos+SAMPLES*2].ljust(SAMPLES*2,b'\0')
            if encode(enc,chunk,SAMPLES,out,PACKET)!=PACKET:raise ValueError('Opus frame')
            yield out.raw
    finally:free_enc(enc)

def decompress(chunks):
    err=I()
    dec=dec_create(16000,1,c.byref(err))
    if not dec:raise RuntimeError('Opus decoder')
    try:
        out=c.create_string_buffer(SAMPLES*2)
        for packet in chunks:
            if len(packet)!=PACKET or decode(dec,packet,PACKET,out,SAMPLES,0)!=SAMPLES:
                raise ValueError('Opus frame')
            yield out.raw
    finally:free_dec(dec)

def frames(read):
    count=0
    while True:
        n=read(1)[0]
        if n==0:return
        if n==255:raise InterruptedError('Cancelled')
        count+=n
        if n>5 or count>501:raise ValueError('Opus stream too long')
        block=read(PACKET*n)
        for i in range(0,len(block),PACKET):yield block[i:i+PACKET]

def send_audio(conn,audio,mood,cue=None,direction=None):
    # First 240 ms promptly, then batches of 100 ms. TCP handles retransmits.
    if direction:
        # Compact mood header: magic, initial mood, count, 3 x 3 byte beats.
        # Leave the last four bytes available for an independent picture.
        base,beats=direction
        if not 0<=base<25 or not 1<=len(beats)<=3:raise ValueError('bad direction')
        name=bytes((0xd5,base,len(beats)))+b''.join(bytes(beat) for beat in beats)
        if len(name)!=3+3*len(beats):raise ValueError('bad beat')
    else:
        name=mood.encode()
        if len(name)>11:raise ValueError('mood too long')
    if cue is not None:name=name.ljust(12,b'\0')+b'M'+bytes(cue)
    block=bytearray(struct.pack('!I16s',len(audio)//2,name))
    for i,packet in enumerate(packets(audio),1):
        block.extend(packet)
        if i==12 or (i>12 and (i-12)%5==0):
            conn.sendall(block)
            block.clear()
    if block:conn.sendall(block)
