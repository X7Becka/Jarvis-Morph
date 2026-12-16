"""Install the pinned CPython 3.13 x86-64 VAD wheel locally on the VPS."""
import hashlib,io,urllib.request,zipfile
from pathlib import Path
url='https://files.pythonhosted.org/packages/5b/a4/8d499e9894afd3eed26765bdae13ee61e65b83d959662aacf8eed0829115/webrtcvad_wheels-2.0.14.post1-cp313-cp313-manylinux2014_x86_64.manylinux_2_17_x86_64.whl'
with urllib.request.urlopen(url,timeout=20) as res:
    data=res.read()
if hashlib.sha256(data).hexdigest()!='70176f1a20edb64d55616161361b0f71105a16041b1e205685c8af3f7c8dc727':
    raise ValueError('WebRTC VAD checksum')
zipfile.ZipFile(io.BytesIO(data)).extractall(Path('vad-lib'))
