"""Generate the PlatformIO library from the verified Xiph Opus 1.5.2 release."""
import hashlib,json,re,shutil,tarfile,urllib.request
from pathlib import Path
cache=Path.home()/'.cache/jarvis/opus'
cache.mkdir(parents=True,exist_ok=True)
archive=cache/'opus.tar.gz'
if not archive.exists():
    urllib.request.urlretrieve('https://downloads.xiph.org/releases/opus/opus-1.5.2.tar.gz',archive)
if hashlib.sha256(archive.read_bytes()).hexdigest()!='65c1d2f78b9f2fb20082c38cbe47c951ad5839345876e46941612ee87f9a7ce1':
    raise ValueError('Opus digest mismatch')
with tarfile.open(archive) as tf: tf.extractall(cache,filter='data')
root=cache/'opus-1.5.2'
lib=Path(__file__).parent/'lib'/'opus'
lib.mkdir(exist_ok=True)
sources=[]
for mk in ('celt','silk','opus'):
    lines=(root/(mk+'_sources.mk')).read_text().replace('\\\n',' ')
    for line in lines.splitlines():
        if line.partition('=')[0].strip() in ('CELT_SOURCES','OPUS_SOURCES','SILK_SOURCES','SILK_SOURCES_FIXED'):
            sources+=line.partition('=')[2].split()
for folder in ('silk','celt','include','src'):
    sources.extend(str(f.relative_to(root)) for f in (root/folder).rglob('*.h'))
for f in sources:
    target=lib/'src'/f
    target.parent.mkdir(parents=True,exist_ok=True)
    shutil.copyfile(root/f,target)
shutil.copyfile(root/'COPYING',lib/'COPYING')
(lib/'src'/'opus.h').write_text('#include "include/opus.h"\n')
(lib/'library.json').write_text(json.dumps(dict(name='opus',version='1.5.2',build=dict(flags=[
 '-DOPUS_BUILD','-DFIXED_POINT=1','-DDISABLE_FLOAT_API','-DVAR_ARRAYS','-DHAVE_LRINTF','-O3',
 '-Isrc/include','-Isrc/celt','-Isrc/silk','-Isrc/silk/fixed','-Isrc/src']))))
