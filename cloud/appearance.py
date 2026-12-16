"""JVS1 screen settings. The cube acknowledges after rendering the new frame."""
import re,struct,time
COLORS=dict(bg='#000000',eye='#00ffff',lip='#ceffff',accent='#00ffff')
# Wire order is fixed by src/look.h.
FIELDS=dict(scale=(126,70,150),gap=(129,90,160),y=(103,80,120),blink=(34,0,100),
            drift=(33,0,100),motion=(1,0,1),idle=(25,0,25),listen=(12,0,24),think=(6,0,24),
            mouth=(1,0,4),width=(17,9,36),baseline=(189,168,198),thick=(2,1,4),
            cheeks=(0,0,2),frame=(0,0,2),labels=(1,0,1),mirror=(0,0,1),speak=(25,0,25))
DEFAULT={**COLORS,**{k:v[0] for k,v in FIELDS.items()}}
def rgb565(value):
    if not re.fullmatch('#[0-9a-fA-F]{6}',value):raise ValueError
    v=int(value[1:],16)
    return (v>>8&0xf800)|(v>>5&0x07e0)|(v>>3&31)
def encode(style):
    if not isinstance(style,dict) or style.keys()!=DEFAULT.keys():raise ValueError
    colors=[rgb565(style[k]) for k in COLORS]
    if colors[0]==colors[1] or style['drift'] not in (0,12,33,60,100):raise ValueError
    if 0<style['blink']<10:raise ValueError
    for k,(_,lo,hi) in FIELDS.items():
        if type(style[k])!=int or not lo<=style[k]<=hi:raise ValueError
    return struct.pack('<4H18B',*colors,*(style[k] for k in FIELDS))
confirmed=None
confirmed_at=0
def sync(conn,read,style):
    global confirmed,confirmed_at
    data=encode(style)
    conn.sendall(data)
    if read(conn,4)!=b'OKV1':raise ConnectionError
    confirmed=data
    confirmed_at=time.monotonic()
def status(style):
    if not confirmed or time.monotonic()-confirmed_at>35:return 'waiting'
    return 'applied' if confirmed==encode(style) else 'pending'
