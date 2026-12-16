import re,zlib,pathlib
s=(pathlib.Path(__file__).resolve().parents[3]/'src/atlas.h').read_text()
a,b=s.split('static const uint8_t atlasData[]={')
data=bytes(map(int,re.findall(r'\d+',b.split('};')[0])))
rows=re.findall(r'[{]([0-9,]+)[}]',a)
assert len(rows)==249
seen=set()
for row in rows:
 start,n,frames,ms=map(int,row.split(',')[:4])
 raw=zlib.decompress(data[start:start+n],-15)
 assert len(raw)==frames*176*22*(2 if int(row.split(',')[-1]) else 1) and raw not in seen
 seen.add(raw)
 pathlib.Path('raw/'+str(start)).write_bytes(raw)
