"""Private dashboard on an SSH-forwarded Unix socket. No audio or HTTP credentials in SQLite."""
from datetime import datetime,timezone
from http.server import BaseHTTPRequestHandler
from pathlib import Path
import hmac,json,secrets,socketserver,sqlite3,threading,time
import appearance,performance as perf

ROOT=Path('/var/lib/jarvis')
MODELS={'deepseek/deepseek-v4.1-flash':('DeepSeek V4.1 Flash',.15,.003,.6),
        'deepseek/deepseek-v4.1-flash-fast':('DeepSeek V4.1 Flash Fast',.16,.016,.58),
        'deepseek/deepseek-v4.1-flash-ultrafast':('DeepSeek V4.1 Flash Ultrafast',1.2,.024,4.8),
        'deepseek/deepseek-v4-pro':('DeepSeek V4 Pro',.66,.022,1.98)}
ASR={'vosk':'Vosk Small RU 0.22','giga':'GigaAM V3 RNNT INT8','tiny':'Whisper Tiny INT8'}
MOODS='neutral suspicious happy surprised sad winking thinking angry confident silly sleepy laughing curious crying confused cool funny excited evil delicious loving shocked relaxed kissy embarrassed'.split()
import body,typed,story
TECHNICAL=body.INSTRUCTIONS+', '.join(MOODS)+'.'
PROMPT_LIMIT=30_000
# Per-request ceilings include reasoning tokens and the spoken JSON response.
EFFORTS={'off':(300,18),'low':(1024,25),'high':(2048,35),'max':(4096,45)}
DEFAULT={'morph':'auto','length':'auto','depth':32,'effort':'off','asr':'vosk','model':next(iter(MODELS)),'prompt':'','days':7}
guard=threading.RLock()
current={}
serial=secrets.randbits(42)
last_seen=0
look=appearance.DEFAULT.copy()
look_version=secrets.token_hex(12)
def dump(x):return json.dumps(x,ensure_ascii=False,separators=(',',':'))
def estimate(model,usage,stamp):
    if not usage or 'prompt_tokens' not in usage:return None
    d=datetime.fromtimestamp(stamp,timezone.utc)
    peak=d.weekday()<5 and (1<=d.hour<4 or 6<=d.hour<10)
    _,a,b,c=MODELS[model]
    inp=usage['prompt_tokens']
    cached=min(inp,(usage.get('prompt_tokens_details') or {}).get('cached_tokens',0))
    return round(((inp-cached)*a+cached*b+usage.get('completion_tokens',0)*c)*(2 if peak else 1)/1e6,9)
def seen():
    global last_seen
    last_seen=time.monotonic()
def begin():
    with guard:
        current.clear()
        current.update(start=time.time(),stage='Распознавание',local=True,ms={})
def update(**kw):
    with guard:current.update(kw)
def timing(stage,t0):
    with guard:current['ms'][stage]=round((time.monotonic()-t0)*1000)
def clean():
    global serial
    with guard,store:
        n=store.execute('delete from turns where ts<?',(time.time()-config['days']*86400,)).rowcount
        n+=store.execute('delete from turns where id <= (select id from turns order by id desc limit 1 offset 500)').rowcount
        if n:serial+=1
def finish(error=None):
    global serial
    with guard:
        try:
            if not current or not config['days'] or isinstance(error,InterruptedError):return
            if error:current['error']=type(error).__name__
            current.pop('stage',None)
            if 'request' in current:
                current['cost']=estimate(current['request']['model'],current.get('usage'),current['start'])
            with store:
                store.execute('insert into turns(ts,record) values(?,?)',(current['start'],dump(current)))
            serial+=1
            clean()
        except Exception as exc:print('panel storage',type(exc).__name__,flush=True)
        finally:current.clear()
def state(rev):
    with guard:
        base=dict(rev=serial,perf=perf.worker.stats(),screenStatus=appearance.status(look),online=bool(last_seen and time.monotonic()-last_seen<55),
                  live=dict(current,ms=current['ms'].copy()) if current and config['days'] else None)
        if rev==serial:return base
        rows=[]
        for i,s in store.execute('select id,record from turns order by id desc'):
            row=json.loads(s)
            if row.get('reply'):row['reply']=row['reply'][:450]
            rows.append(dict(id=i,model=row.get('request',{}).get('model'),**{k:row[k] for k in ('start','text','reply','trace','local','ms','cost','error','mood','tokens') if k in row}))
        return dict(**base,rows=rows,themes=themes(),look=look,lookVersion=look_version,lookDefault=appearance.DEFAULT,config=config.copy(),presets=presets(),recognizers=ASR,models={k:v[0] for k,v in MODELS.items()},technical=story.instructions(TECHNICAL,config["length"]),default=DEFAULT['prompt'])
def facts():
    return [dict(id=i,text=t) for i,t in db.execute('select id,fact from facts order by id desc')]
def presets():
    return [dict(id=i,name=n,prompt=t) for i,n,t in store.execute(
        'select id,name,prompt from presets order by id')]

class StaleSettings(Exception):pass

def save_settings(p,remove=False):
    items={x['id']:x for x in presets()}
    if p.get('version')!=config.get('version'):raise StaleSettings
    key=p.get('preset',config['preset'])
    if key is not None and (type(key)!=int or key not in items):raise ValueError
    new=config.copy()
    with store:
        if remove:
            if key is None or key==config['preset']:raise ValueError
            store.execute('delete from presets where id=?',(key,))
        else:
            name=p.get('name',items.get(key,{}).get('name','')).strip()
            prompt=p['prompt'].strip()
            length=p.get('length',config['length'])
            depth=p.get('depth',config['depth'])
            if length not in story.MODES or type(depth)!=int or depth not in story.DEPTHS:raise ValueError
            new.update(length=length,depth=depth)
            effort=p.get('effort',config['effort'])
            if effort not in EFFORTS:raise ValueError
            engine=p.get('asr',config['asr'])
            if engine not in ASR or p['model'] not in MODELS or p['days'] not in (0,1,7,30):raise ValueError
            if not 1<=len(name)<=80 or len(prompt)>PROMPT_LIMIT:raise ValueError
            if any(x['name'].casefold()==name.casefold() for i,x in items.items() if i!=key):raise ValueError
            if key is None:
                key=store.execute('insert into presets(name,prompt) values(?,?)',(name,prompt)).lastrowid
            else:
                store.execute('update presets set name=?,prompt=? where id=?',(name,prompt,key))
            new.update(effort=effort,asr=engine,model=p['model'],days=p['days'])
            if p.get('activate',True) or key==config['preset']:
                new.update(preset=key,prompt=prompt)
        new['version']=secrets.token_hex(12)
        store.execute('insert or replace into settings values(1,?)',(dump(new),))
    if new['asr']!='giga':perf.worker.stop('switch')
    config.update(new)
    story.trim(history,config["depth"])
    clean()
    return dict(ok=True,config=new,presets=presets(),selected=new['preset'] if remove else key)

def themes():
    return [dict(id=i,name=n,look=json.loads(data)) for i,n,data in
            store.execute('select id,name,data from themes order by id')]

def mutate(action,p):
    global serial,look,look_version
    with guard:
        if action=='morph':
            if p.get('before')!=config['morph']:raise StaleSettings
            if p['mode'] not in ('auto','stories','off'):raise ValueError
            new=dict(config,morph=p['mode'])
            with store:store.execute('insert or replace into settings values(1,?)',(dump(new),))
            config.update(new)
            serial+=1
            return dict(ok=True,mode=config['morph'])
        if action=='performance':
            opts=p['options']
            perf.validate(opts)
            if p.get('before')!=perf.settings:raise StaleSettings
            with store:store.execute('insert or replace into settings values(3,?)',(dump(opts),))
            perf.settings=opts.copy()
            if not opts['repeat']:perf.recent.clear()
            if not opts['cache']:perf.audio.clear()
            perf.worker.tick(config['asr'])
            return {'ok':True}
        if action=='worker':
            if p['cmd']=='load':
                if config['asr']!='giga' or (perf.settings['pressure'] and perf.available()<600 and not perf.worker.proc):raise ValueError
                perf.worker.start()
            elif p['cmd']=='unload':perf.worker.stop('manual')
            elif p['cmd']=='flush':
                perf.audio.clear()
                perf.hits=0
            else:raise ValueError
            return {'ok':True}
        if action in ('theme','delete-theme'):
            name=p['name'].strip()
            if not 1<=len(name)<=60:raise ValueError
            row=store.execute('select id from themes where name=?',(name,)).fetchone()
            if (row[0] if row else None)!=p.get('id'):raise StaleSettings
            with store:
                if action=='delete-theme':
                    if not row:raise ValueError
                    store.execute('delete from themes where id=?',row)
                else:
                    appearance.encode(p['look'])
                    store.execute('insert or replace into themes(name,data) values(?,?)',(name,dump(p['look'])))
            serial+=1
            return dict(ok=True,themes=themes())
        if action=='look':
            if p.get('version')!=look_version:raise StaleSettings
            appearance.encode(p['look'])
            with store:store.execute('insert or replace into settings values(2,?)',(dump(p['look']),))
            look=p['look']
            look_version=secrets.token_hex(12)
            serial+=1
            return dict(ok=True,look=look,lookVersion=look_version)
        if action in ('settings','delete-preset'):
            result=save_settings(p,action=='delete-preset')
            serial+=1
            return result
        elif action=='purge':
            with store:store.execute('delete from turns')
        elif action=='clear-context':
            history.clear()
            perf.recent.clear()
        elif action in ('fact','forget'):
            with db:
                if action=='forget' or p.get('id') is not None:
                    # SQLite may reuse a deleted row id. Compare the old text too.
                    if db.execute('delete from facts where id=? and fact=?',(int(p['id']),p['before'])).rowcount!=1:
                        raise ValueError
                if action=='fact':
                    fact=p['text'].strip()
                    if not 1<=len(fact)<=180 or len(facts())>=12:raise ValueError
                    db.execute('insert into facts(fact) values(?)',(fact,))
        else:raise ValueError
        serial+=1
        return {'ok':True}
def sign(key,stamp):
    return stamp+b'.'+hmac.digest(key,stamp,'sha256').hex().encode()
def authorized(header):
    if not header.startswith(b'Bearer '):return False
    value=header[7:]
    stamp=value.split(b'.',1)[0]
    return (len(stamp)==10 and stamp.isdigit() and 0<=time.time()-int(stamp)<43200
            and hmac.compare_digest(value,sign(token,stamp)))
class Handler(BaseHTTPRequestHandler):
    def log_message(self,*a):pass
    def reply(self,code,body,kind='application/json'):
        blob=body if isinstance(body,bytes) else dump(body).encode()
        self.send_response(code)
        for k,v in [('Content-Type',kind+'; charset=utf-8'),('Content-Length',str(len(blob))),
                    ('Cache-Control','no-store'),('Referrer-Policy','no-referrer'),
                    ('X-Content-Type-Options','nosniff'),('X-Frame-Options','DENY'),
                    ('Content-Security-Policy',"default-src 'none'; script-src 'self'; style-src 'self' 'unsafe-inline'; connect-src 'self'; img-src 'self'; base-uri 'none'; frame-ancestors 'none'; form-action 'none'")]:
            self.send_header(k,v)
        self.end_headers();self.wfile.write(blob)
    def allowed(self):
        return self.headers.get('Host')=='127.0.0.1:18765' and self.headers.get('Origin','http://127.0.0.1:18765')=='http://127.0.0.1:18765'
    def do_GET(self):
        if not self.allowed():return self.reply(403,{})
        if self.path.startswith('/auth/') and len(self.path)==38:
            return self.reply(200,hmac.digest(token,self.path.encode(),'sha256').hex())
        if self.path=='/':return self.reply(200,Path('panel.html').read_bytes().replace(b'__PROMPT_LIMIT__',str(PROMPT_LIMIT).encode()),'text/html')
        if self.path=='/atlas.webp':return self.reply(200,Path('atlas.webp').read_bytes(),'image/webp')
        if self.path=='/look.js':return self.reply(200,Path('look.js').read_bytes(),'text/javascript')
        if self.path=='/panel.js':return self.reply(200,Path('panel.js').read_bytes(),'text/javascript')
        self.reply(404,{})
    def do_POST(self):
        if not self.allowed() or not authorized(self.headers.get('Authorization','').encode()):
            return self.reply(403,{})
        try:
            n=int(self.headers.get('Content-Length','0'))
            # A JSON-escaped Unicode character can take 12 bytes.
            limit=12*PROMPT_LIMIT+8192 if self.path=='/api/settings' else 32768
            if not 1<=n<=limit:raise ValueError
            p=json.loads(self.rfile.read(n))
            action=self.path.removeprefix('/api/')
            if action=='state':
                data=state(p.get('rev'))
                data['typed']=typed.status(p.get('ticket'))
            elif action=='text':
                if not turn.acquire(timeout=.15):return self.reply(409,{})
                try:data=typed.submit(p['text'])
                finally:turn.release()
            elif action=='detail':
                with guard:
                    row=store.execute('select record from turns where id=?',(int(p['id']),)).fetchone()
                if not row:return self.reply(404,{})
                data=json.loads(row[0])
            else:
                if not turn.acquire(timeout=.15):return self.reply(409,{})
                try:
                    data=dict(facts=facts(),context=len(history)//2,depth=config['depth'],chars=sum(len(m['content']) for m in history)) if action=='memory' else mutate(action,p)
                finally:turn.release()
            self.reply(200,data)
        except typed.Busy:self.reply(409,{})
        except typed.Offline:self.reply(503,{})
        except StaleSettings:self.reply(412,{})
        except (ValueError,TypeError,KeyError,AttributeError):self.reply(400,{})
        except (BrokenPipeError,ConnectionResetError):pass
        except Exception:self.reply(500,{})
class Local(socketserver.UnixStreamServer):
    def get_request(self):
        sock,addr=super().get_request()
        sock.settimeout(4)
        return sock,addr
    def handle_error(self,*a):pass
    def service_actions(self):
        if time.monotonic()>=self.next_clean:
            self.next_clean=time.monotonic()+60
            try:clean()
            except sqlite3.Error:pass
def start(lock,storage,context):
    global turn,db,history,store,config,token,look
    turn,db,history=lock,storage,context
    store=sqlite3.connect(ROOT/'panel.db',check_same_thread=False)
    store.executescript('pragma secure_delete=on; create table if not exists turns(id integer primary key autoincrement, ts real,record text); create table if not exists settings(id integer primary key,value text);')
    row=store.execute('select value from settings where id=1').fetchone()
    saved=store.execute('select value from settings where id=2').fetchone()
    look=json.loads(saved[0]) if saved else appearance.DEFAULT.copy()
    appearance.encode(look)
    options=store.execute('select value from settings where id=3').fetchone()
    perf.settings=perf.DEFAULT.copy()
    if options:
        saved_opts=json.loads(options[0])
        perf.validate(saved_opts)
        perf.settings=saved_opts
    config=DEFAULT.copy()
    if row:config.update(json.loads(row[0]))
    with store:
        store.execute('create table if not exists themes(id integer primary key autoincrement,name text unique not null,data text not null)')
        store.execute('create table if not exists presets(id integer primary key autoincrement,name text not null,prompt text not null)')
        if 'preset' not in config:
            key=store.execute('insert into presets(name,prompt) values(?,?)',('Джарвис',config['prompt'])).lastrowid
            config.update(preset=key,version=secrets.token_hex(12))
            store.execute('insert or replace into settings values(1,?)',(dump(config),))
    clean()
    key=ROOT/'panel.key'
    if not key.exists():key.write_text(secrets.token_hex(32))
    key.chmod(0o600)
    token=key.read_bytes().strip()
    if len(token)!=64:raise ValueError('Bad panel key')
    path=ROOT/'panel.sock'
    if path.is_socket():path.unlink()
    server=Local(str(path),Handler)
    server.next_clean=time.monotonic()+60
    threading.Thread(target=server.serve_forever,daemon=True).start()
