"""Generate firmware spans and Russian forms. See ATLAS.md for dependencies."""
from pathlib import Path
import io,json,itertools,zlib
from ink import mask,scene,S,ACCENTS
labels=[]
cache=Path.home()/".cache/jarvis/ink"
cache.mkdir(parents=True,exist_ok=True)
import cairosvg,pymorphy3
from PIL import Image
here=Path(__file__).parent
root=here.parents[1]
svg=Path.home()/'.cache/jarvis/atlas/package'
m=pymorphy3.MorphAnalyzer()
def norm(s):return s.lower().replace('ё','е')
def forms(s):
    p=m.parse(s)[0]
    return {norm(s)}|{norm(f.word) for f in p.lexeme if f.tag.POS in ('NOUN','ADJF','VERB','INFN')}
palette={}
for line in (here/'colors.txt').read_text().splitlines():
    if not line or line.startswith('#'):continue
    code,*keys=line.split()
    for key in keys:
        assert key not in palette
        palette[key]=code
colors=[palette[k] for k in 'кораблик тучка кит птица сердце'.split()]
names=[];words={};modes=[];data=[];rows=[];seen=set()
sheet=Image.new('RGB',(16*72,16*72),'#101426')
for line in (here/'atlas.txt').read_text().splitlines():
    if line.startswith('@'):
        modes.append(line[1:])
        continue
    e,*terms=line.split()
    i=len(names)+6
    colors.append(palette[terms[0]])
    names.append(terms[0].capitalize().replace('-',' '))
    for term in terms:
        for phrase in itertools.product(*(forms(s) for s in term.split('-'))):
            words.setdefault(' '.join(phrase),i)
    obj=None
    if i<=250:
        file=here/'kolobok.svg' if e=='kolobok' else svg/('-'.join(f'{ord(c):x}' for c in e if ord(c)!=65039 or '‍' in e)+'.svg')
        raw=cairosvg.svg2png(url=str(file),output_width=144,output_height=144)
        im=Image.open(io.BytesIO(raw)).convert('RGBA')
        assert im.getbbox() and im.tobytes() not in seen
        seen.add(im.tobytes())
        obj=mask(im)
    frames=20 if i in (6,7,8,9,10,11,20,24,25,26,27,32,87) else 16
    images=[scene(i,obj,k/frames) for k in range(frames)]
    label=images[0][1]
    labels.append(label)
    pics=[pic for pic,_,_ in images]
    assert all(pic.getbbox() for pic in pics) and len({pic.tobytes() for pic in pics})>=6,(i,label)
    if i in (6,7,9,46,86,115,166,191):
        pics[0].save(cache/f'{i}.gif',save_all=True,append_images=pics[1:],duration=55,loop=0)
    thumb=pics[4].resize((68,68))
    sheet.paste('#'+colors[-1],((i-6)%16*72,(i-6)//16*72,(i-6)%16*72+68,(i-6)//16*72+68),thumb)
    raw=b''.join(pic.tobytes() for pic in pics)
    if i in ACCENTS:
        raw+=b''.join(pic[2].tobytes() for pic in images)
    buf=zlib.compressobj(9,zlib.DEFLATED,-15)
    stream=buf.compress(raw)+buf.flush()
    assert zlib.decompress(stream,-15)==raw
    ms=680 if frames==20 else 1080
    bounds=[pic.getbbox() for pic in pics]
    x,y=min(b[0] for b in bounds),min(b[1] for b in bounds)
    w,h=max(b[2] for b in bounds)-x,max(b[3] for b in bounds)-y
    factor=min((188 if frames==20 else 220)/w,220/h)
    assert factor>1
    rows.append((len(data),len(stream),frames,ms,x,y,w,h,round(factor*w),round(factor*h),ACCENTS.get(i,0)))
    data+=stream
assert len(names)==249 and len(palette)==254
sheet.save(cache/'sheet.png')
with (root/'src/atlas.h').open('w') as f:
    print('// Generated from Twemoji (CC BY 4.0) and kolobok.svg. See scene-lab/morph/ATLAS.md.\n#pragma once\nconstexpr int lastMorph=254;\nstruct AtlasEntry {uint32_t offset; uint16_t bytes,frames,ms; uint8_t x,y,w,h,width,height; uint16_t accent;};\nstatic const AtlasEntry atlasIndex[]={',file=f)
    for row in rows:print('{'+','.join(map(str,row))+'},',file=f)
    print('};\nstatic const uint8_t atlasData[]={',file=f)
    for n in range(0,len(data),48):print(','.join(map(str,data[n:n+48]))+',',file=f)
    print('};',file=f)
    def rgb565(h):
        c=int(h,16)
        return ((c>>8)&0xf800)|((c>>5)&0x7e0)|((c>>3)&31)
    print('static constexpr uint16_t sceneColors[]={0,'+','.join(hex(rgb565(h)) for h in colors)+'};',file=f)
(root/'cloud/atlas.json').write_text(json.dumps(dict(names=names,words=words),ensure_ascii=False,sort_keys=True))
print(len(data),len(words),modes)
# Keep the offline catalogue in the control panel in sync with the firmware.
entries=['Кораблик · плывёт','Тучка · идёт дождь','Кит · пускает фонтан','Птица · машет крыльями','Сердце · пульсирует']
entries.extend(name+' · '+label.lower() for name,label in zip(names,labels,strict=True))
panel=root/'cloud/panel.html'
s=panel.read_text()
a=s.index('<!-- catalog -->')
b=s.index('<!-- /catalog -->')
tiles=''.join(f'<span><i aria-hidden="true" style="background-position:-{j%16*96}px -{j//16*96}px"></i>{item}</span>' for j,item in enumerate(entries))
panel.write_text(s[:a]+'<!-- catalog -->\n'+tiles+'\n'+s[b:])
