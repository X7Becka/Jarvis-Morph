"""Pack colour thumbnails from frames produced by check.cpp."""
from pathlib import Path
from PIL import Image
import array
root=Path(__file__).resolve().parents[3]
sheet=Image.new('RGB',(16*96,16*96))
for j in range(254):
    raw=Path('raw',str(j+1)+'.rgb').read_bytes()
    pixels=array.array('H',raw)
    pixels.byteswap()
    assert len(pixels)==240*240 and 1<=len(set(pixels)-{0})<=2
    im=Image.frombytes('RGB',(240,240),pixels.tobytes(),'raw','BGR;16')
    sheet.paste(im.resize((96,96),Image.Resampling.LANCZOS),(j%16*96,j//16*96))
sheet.save(root/'cloud/atlas.webp',quality=90)
