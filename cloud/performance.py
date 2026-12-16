"""One voice turn at a time. Only the owner of the turn lock manages the worker."""
from collections import OrderedDict,deque
from pathlib import Path
import json,os,select,socket,struct,subprocess,sys,threading,time
sys.path.insert(0,str(Path(__file__).resolve().parent/'vad-lib'))
try:
    import webrtcvad
except ImportError:
    webrtcvad=None

DEFAULT=dict(minutes=10,preload=False,pressure=True,vad=True,early=True,cache=True,repeat=True)
settings=DEFAULT.copy()
recent=deque(maxlen=20)
audio=OrderedDict()
hits=0
last={}
clock=time.monotonic
MiB=1024**2
CG=Path('/sys/fs/cgroup')/Path('/proc/self/cgroup').read_text().split('0::')[-1].strip().lstrip('/')

def validate(options):
    if not isinstance(options,dict) or options.keys()!=DEFAULT.keys():raise ValueError
    for k,v in options.items():
        if type(v)!=type(DEFAULT[k]):raise ValueError
    if not 1<=options['minutes']<=120:raise ValueError
    if options['early'] and not options['vad']:raise ValueError

def number(path):
    try:return round(int(path.read_text())/MiB)
    except (OSError,ValueError):return None

def available():
    return int(Path('/proc/meminfo').read_text().split('MemAvailable:')[1].split()[0])//1024

def rss(pid):
    try:return int(Path(f'/proc/{pid}/status').read_text().split('VmRSS:')[1].split()[0])//1024
    except (OSError,IndexError):return 0

def cpu_ticks():
    ticks=list(map(int,Path('/proc/stat').read_text().splitlines()[0].split()[1:9]))
    return sum(ticks),ticks[3]+ticks[4]

def cache_put(key,pcm):
    audio[key]=pcm
    audio.move_to_end(key)
    while len(audio)>48 or sum(map(len,audio.values()))>8*MiB:
        audio.popitem(last=False)

class Worker:
    def __init__(self):
        self.proc=None
        self.sock=None
        self.ready=False
        self.load=None
        self.used=0
        self.reason='idle'
        self.pending=False
        self.cpu=None
        self.ticks=cpu_ticks()

    def stop(self,reason):
        p=self.proc
        self.proc=None
        self.ready=self.pending=False
        self.reason=reason
        if self.sock:
            self.sock.close()
            self.sock=None
        if p:
            if p.poll() is None:p.terminate()
            try:p.wait(timeout=1)
            except subprocess.TimeoutExpired:
                p.kill()
                p.wait()

    def start(self):
        if self.proc and self.proc.poll() is not None:self.stop('error')
        self.used=clock()
        if self.proc:return
        self.reason='loading'
        self.load=None
        self.started=clock()
        a,b=socket.socketpair()
        try:
            with b:
                self.proc=subprocess.Popen([sys.executable,'-u','stream_asr.py','worker'],stdin=b,stdout=b)
            self.sock=a
            a.settimeout(10)
        except BaseException:
            a.close()
            self.stop('error')
            raise

    def read(self):
        data=bytearray()
        while len(data)<65536:
            part=self.sock.recv(4096)
            if not part:raise EOFError('ASR worker stopped')
            data.extend(part)
            if data.endswith(b'\n'):return json.loads(data)
        raise ValueError('Oversize ASR result')

    def check(self,block=False):
        if not self.proc:return False
        if self.proc.poll() is not None:raise EOFError
        if not self.ready and (block or select.select([self.sock],[],[],0)[0]):
            self.load=self.read()['load']
            self.ready=True
            self.reason='ready'
        return self.ready

    def submit(self,data):
        if self.pending:raise RuntimeError('ASR already active')
        self.check(True)
        self.sock.sendall(struct.pack('!I',len(data))+data)
        self.pending=True

    def collect(self):
        result=self.read()
        self.pending=False
        self.used=clock()
        return result

    def tick(self,engine):
        if not self.proc:return
        if engine!='giga':return self.stop('switch')
        if self.pending:return self.stop('cancel')
        if settings['pressure'] and available()<256:return self.stop('pressure')
        if clock()-self.used>=settings['minutes']*60:return self.stop('timeout')
        if not self.check() and clock()-self.started>15:self.stop('error')

    def stats(self):
        total,idle=cpu_ticks()
        delta=total-self.ticks[0]
        if delta>=20:
            self.cpu=max(0,min(100,round(100*(1-(idle-self.ticks[1])/delta))))
            self.ticks=total,idle
        p=self.proc
        return dict(options=settings.copy(),state=self.reason,loaded=self.ready,
                    pid=p.pid if p else None,rss=rss(p.pid) if p else 0,
                    remaining=max(0,round(settings['minutes']*60-(clock()-self.used))) if p else None,
                    load=self.load,cpu=self.cpu,available=available(),memory=number(CG/'memory.current'),
                    limit=number(CG/'memory.max'),cache=len(audio),hits=hits,last=last.copy())

worker=Worker()

def watchdog(lock,config):
    def loop():
        while True:
            time.sleep(1)
            if not lock.acquire(False):continue
            try:worker.tick(config['asr'])
            except Exception:worker.stop('error')
            finally:lock.release()
    if config['asr']=='giga' and settings['preload'] and (not settings['pressure'] or available()>=600):
        worker.start()
    threading.Thread(target=loop,daemon=True).start()

class Utterance:
    # VAD operates on 20 ms frames. Keep 160 ms pre-roll and 180 ms post-roll.
    def __init__(self):
        self.data=bytearray()
        self.vad=webrtcvad.Vad(1) if settings['vad'] and webrtcvad else None
        self.first=self.end=None
        self.early_end=None
        self.speech=0
        self.error=False
        self.warm=worker.ready
        try:worker.start()
        except OSError:self.error=True

    def add(self,frame,stream=True):
        self.data.extend(frame)
        if not self.vad:return
        if self.vad.is_speech(frame.ljust(640,b'\0'),16000):
            if self.first is None:self.first=len(self.data)-len(frame)
            self.end=len(self.data)
            self.speech+=len(frame)
        if (stream and settings['early'] and self.end and self.early_end is None and not self.error
            and self.speech>=6*640 and len(self.data)-self.end>=12*640):
            try:
                if worker.check():
                    worker.submit(self.trim())
                    self.early_end=self.end
            except (OSError,EOFError,ValueError,RuntimeError,KeyError):
                self.error=True

    def trim(self):
        if not self.end or self.speech<3*640:return self.data
        return self.data[max(0,self.first-8*640):self.end+9*640]

    def finish(self):
        global last
        if self.error:raise RuntimeError('ASR unavailable')
        data=self.trim()
        took_early=self.early_end is not None and self.early_end==self.end
        result=worker.collect() if self.early_end is not None else None
        if not took_early:
            worker.submit(data)
            result=worker.collect()
        # If cropping lost a quiet word, retry the untrimmed audio on an empty result.
        if not result['text'] and len(data)!=len(self.data):
            data=self.data
            worker.submit(data)
            result=worker.collect()
            took_early=False
        last=dict(warm=self.warm,load=0 if self.warm else worker.load,decode=result['decode'],
                  speech=round(self.speech/32) if self.vad else None,
                  silence=round((len(self.data)-self.speech)/32) if self.vad else None,
                  trimmed=round((len(self.data)-len(data))/32),early=took_early)
        return result['text']
