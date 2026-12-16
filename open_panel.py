"""Start the Windows loopback tunnel on demand and open a 12-hour panel session."""
import os,subprocess,sys,urllib.request,json,time,secrets,re
from pathlib import Path
URL='http://127.0.0.1:18765'
SSH=[str(Path(os.environ['SystemRoot'])/'System32/OpenSSH/ssh.exe'),'-F',str(Path.home()/'.ssh/config'),'-o','BatchMode=yes','-o','StrictHostKeyChecking=yes','-o','ConnectTimeout=8']
opts=dict(stdin=subprocess.DEVNULL,stderr=subprocess.DEVNULL,creationflags=subprocess.CREATE_NO_WINDOW)
client=urllib.request.build_opener(urllib.request.ProxyHandler({}))
def generate():
    challenge='/auth/'+secrets.token_hex(16)
    code='import hmac,time; key=open("/var/lib/jarvis/panel.key","rb").read().strip();stamp=str(int(time.time())).encode();print(hmac.digest(key,b"'+challenge+'","sha256").hex(),stamp.decode()+"."+hmac.digest(key,stamp,"sha256").hex())'
    proof,ticket=subprocess.check_output([*SSH,'jarvis-host',"python3 -I -c '"+code+"'"],timeout=14,**opts).decode().split()
    if not re.fullmatch('[0-9]{10}[.][0-9a-f]{64}',ticket):raise ValueError('Invalid session')
    def ready():
        try:
            with client.open(URL+challenge,timeout=2) as res:
                return json.load(res)==proof
        except (OSError,ValueError):return False
    if not ready():
        p=subprocess.Popen([*SSH,'-N','-T','-o','ExitOnForwardFailure=yes','-o','ServerAliveInterval=30','-o','ServerAliveCountMax=3','-L','127.0.0.1:18765:/var/lib/jarvis/panel.sock','jarvis-host'],stdout=subprocess.DEVNULL,**opts)
        for _ in range(25):
            time.sleep(.25)
            if ready():break
            if p.poll() is not None:raise RuntimeError('SSH tunnel failed')
        else:
            p.terminate()
            raise TimeoutError('Tunnel unavailable')
    return ticket
if __name__=='__main__':
    try:
        phase='SSH'
        ticket=generate()
        phase='Browser'
        if '--test' in sys.argv:
            req=urllib.request.Request(URL+'/api/state',b'{}',{'Authorization':'Bearer '+ticket})
            with client.open(req,timeout=5) as r:
                state=json.load(r)
                print('Panel OK, records',len(state['rows']),'device recent',state['online'])
        else:os.startfile(URL+'/#'+ticket)
    except Exception as e:
        if '--test' in sys.argv:raise
        import ctypes
        info=f'{phase} {type(e).__name__} {getattr(e,"winerror",None)} {getattr(e,"returncode",None)}'
        (Path(__file__).parent/'launcher.log').write_text(info)
        ctypes.windll.user32.MessageBoxW(0,'Панель не открылась. '+info,'Джарвис',16)
