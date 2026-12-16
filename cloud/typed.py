"""One pending message per physical cube. Only a fresh JVT1 heartbeat enables input."""
import secrets,time,threading

lock=threading.Lock()
last=None
job={}
class Offline(Exception):pass
class Busy(Exception):pass

def expire(now):
    if job.get('stage')=='queued' and now>=job['until']:
        job.update(stage='expired',until=now+60)
        job.pop('text',None)
    if job and job['stage'] in ('expired','done','failed','stopped') and now>=job['until']:
        job.clear()

def online(now):
    return last is not None and now-last<10

def submit(text):
    if not isinstance(text,str) or not 1<=len(text.strip())<=2000 or '\0' in text:raise ValueError
    with lock:
        now=time.monotonic()
        expire(now)
        if job.get('stage') in ('queued','playing'):raise Busy
        if not online(now):raise Offline
        job.clear()
        job.update(id=secrets.token_hex(12),text=text.strip(),stage='queued',until=now+12)
        return {'id':job['id']}

def heartbeat():
    global last
    with lock:
        last=time.monotonic()
        expire(last)
        return bytes([job.get('stage')=='queued'])

def take():
    with lock:
        expire(time.monotonic())
        if job.get('stage')!='queued':return None
        job['stage']='playing'
        return job.pop('text')

def finish(ok,reply,stopped=False):
    global last
    with lock:
        now=time.monotonic()
        if ok:last=now
        job.update(stage='stopped' if stopped else 'done' if ok else 'failed',reply=reply,until=now+60)

def status(ticket):
    with lock:
        now=time.monotonic()
        expire(now)
        info=dict(online=online(now),busy=job.get('stage') in ('queued','playing'))
        if ticket and ticket==job.get('id'):
            info.update(stage=job['stage'],reply=job.get('reply',''))
        return info
