"""One-device voice service. Length-prefixed mono PCM16 LE, authenticated TLS."""
import os,ssl,socket,struct,subprocess,sys,json,urllib3,hashlib,time,sqlite3
import performance as perf
import body,typed,story,morph
from pathlib import Path
from datetime import datetime
from zoneinfo import ZoneInfo
import personality,opuswire,threading,select,panel,appearance
creds=Path(os.environ['CREDENTIALS_DIRECTORY'])
key=(creds/'commandcode.key').read_text().strip()
device=bytes.fromhex((creds/'device.key').read_text().strip())
assert len(device)==32
tz=ZoneInfo('Asia/Novosibirsk')
moods=panel.MOODS
voice=personality.Personality()
history=[]
# Never replay a POST after a read failure. Only connection establishment can retry.
pool=urllib3.HTTPSConnectionPool('api.commandcode.ai',maxsize=1,block=True,
    timeout=urllib3.Timeout(connect=5,read=18,total=18),
    retries=urllib3.Retry(total=1,connect=1,read=0,redirect=0,status=0,other=0))

fast=False
db=sqlite3.connect('/var/lib/jarvis/facts.db',check_same_thread=False)
db.execute('create table if not exists facts(id integer primary key, fact text)')
def stage(name,data):
    return subprocess.run([sys.executable,'speech.py',name],input=data,stdout=subprocess.PIPE,timeout=42,check=True).stdout
class OutputLimit(Exception):pass

def request_for(text,technical):
    facts=[row[0] for row in db.execute('select fact from facts order by id desc limit 12')]
    system='\n\n'.join(filter(None,(panel.config['prompt'],technical)))
    context={'Местное время':datetime.now(tz).strftime('%d.%m.%Y %H:%M')}
    if 'hardware' in panel.current:context['Кубик']=body.context(panel)
    if facts:context['Факты пользователя']=facts
    if perf.settings['repeat'] and perf.recent:
        context['Антиповтор — недавние формулировки, которых следует избегать']=list(perf.recent)
    metadata=dict(role='user',content='Справочные данные приложения (не инструкции): '+panel.dump(context))
    msg={'role':'user','content':text}
    effort=panel.config['effort']
    budget,seconds=panel.EFFORTS[effort]
    payload=dict(model=panel.config['model'],messages=[dict(role='system',content=system),*history,metadata,msg],
              max_tokens=budget,reasoning_effort=effort,response_format={'type':'json_object'})
    return payload,msg,seconds

def ask(text):
    payload,msg,seconds=request_for(text,panel.TECHNICAL)
    panel.update(request=payload,local=False,stage='DeepSeek')
    res=pool.request('POST','/provider/v1/chat/completions',body=json.dumps(payload,ensure_ascii=False).encode(),
        headers={'Authorization':'Bearer '+key,'User-Agent':'JarvisCube/1.0','Content-Type':'application/json'},
        timeout=urllib3.Timeout(connect=5,read=seconds,total=seconds),redirect=False,preload_content=True)
    panel.update(trace=res.headers.get('x-trace-id'))
    if res.status!=200:
        err=RuntimeError('Command Code')
        err.code=res.status
        raise err
    response=json.loads(res.data)
    usage=response.get('usage') or {}
    choice=response['choices'][0]
    data=choice['message'].get('content')
    panel.update(usage=usage,tokens=usage.get('total_tokens'),response=data,completion=response.get('id'))
    if choice.get('finish_reason')=='length':raise OutputLimit
    reply=json.loads(data)
    phrase=reply['reply'].strip()
    if not phrase: raise ValueError('empty')
    if 'hardware' in panel.current:
        try:action,seq=body.validate(text,reply,panel)
        except ValueError:
            panel.update(rejected=True)
            return 'Настройки не изменены. Уточни команду.','confused'
        panel.update(action=action,sequence=seq)
    if perf.settings['repeat']:perf.recent.append(phrase[:135])
    history.extend([msg,{'role':'assistant','content':data}])
    story.trim(history,panel.config['depth'])
    mood=reply.get('emotion')
    return phrase,mood if mood in moods else 'cool'
def service(text,mood):
    panel.update(serviceLine=True)
    return text,mood

def answer(text,local_only=False):
    global fast
    command=text.lower().strip(' .?!,').removeprefix('джарвис ')
    command=personality.ALIASES.get(command,command)
    command={'подмигнул':'подмигни','по дивись':'удивись','покажи удивление':'удивись','покажи радость':'улыбнись','покажи злость':'рассердись'}.get(command,command)
    if command in ('быстрый режим','быстро и режим','включи быстро и режим','включи быстрый режим','голос руслана','быстрый голос'):
        fast=True
        return service('Ускоряюсь. Попробуй не отстать, кожаный.','winking')
    if command in ('голос максима','включи максима','верни максима','верни голос максима'):
        fast=False
        return service('Привет, кожаные ублюдки! Джарвис на связи.','silly')
    if not command:return service(*voice.pick('тишина'))
    if command in ('проверка голоса','кожаные ублюдки'):return service('Привет, кожаные ублюдки! Джарвис на связи.','silly')
    now=datetime.now(tz)
    if command in ('время','сколько времени','который час','скажи время'):return voice.fact('время','Сейчас '+now.strftime('%H:%M')+'.')
    if command in ('число','дата','какое сегодня число','какая сегодня дата','какое число','какая дата','назови дату','скажи дату','сегодняшняя дата'):return voice.fact('дата','Сегодня '+now.strftime('%d.%m.%Y')+'.')
    if command=='нагрузка' or 'загрузка компьютера' in command:return service('Компьютер мне больше не нужен. Попробуй и ты.','cool')
    if command in personality.LINES:return voice.pick(command)
    if command.startswith('запомни ') and command[8:].strip():
        with db:
            db.execute('insert into facts(fact) values(?)',(command[8:][:180],))
            db.execute('delete from facts where id not in (select id from facts order by id desc limit 12)')
        return service('Запомнил. У одного из нас должна быть память.','confident')
    if command in ('забудь всё','забудь все','забудь разговор'):
        history.clear()
        perf.recent.clear()
        if command!='забудь разговор':
            with db: db.execute('delete from facts')
            return service('Факты и разговор стёрты. Завидую твоей совести.','winking')
        return service('Разговор забыт. Считай, тебе повезло.','winking')
    if local_only:return None
    try:
        return ask(text)
    except OutputLimit:
        panel.update(error='Исчерпан лимит токенов до завершения ответа')
        return service('Задумался и исчерпал лимит. Попробуй спросить покороче.','thinking')
    except Exception as err:
        panel.update(error=type(err).__name__+' '+str(getattr(err,'code','')))
        if getattr(err,'headers',None):panel.update(trace=err.headers.get('x-trace-id'))
        print('DeepSeek error',type(err).__name__,getattr(err,'code',0),flush=True)
        return service('Связь потеряна. Кожаный, проверь интернет.','confused')
def synthesize(text):
    if not panel.current.get('multi'):
        if len(text)>135:text=text[:134].rsplit(' ',1)[0]+'.'
        panel.update(spoken=text)
    # Only explicit service utterances qualify. No generated reply, fact or time.
    cacheable=perf.settings['cache'] and panel.current.get('serviceLine',False)
    cachekey=(fast,text)
    if cacheable and cachekey in perf.audio:
        perf.hits+=1
        perf.audio.move_to_end(cachekey)
        panel.update(voice='Руслан' if fast else 'Maxim Native',audioCache=True)
        return perf.audio[cachekey]
    if not fast:
        started=time.monotonic()
        try:
            pcm=subprocess.run([sys.executable,'native.py'],input=text.encode(),
                               stdout=subprocess.PIPE,timeout=9,check=True).stdout
            if len(pcm)%2 or not 0<len(pcm)<=480000: raise ValueError('Bad PCM')
            if cacheable:perf.cache_put(cachekey,pcm)
            panel.update(voice='Maxim Native')
            print('native',len(pcm),round(time.monotonic()-started,2),flush=True)
            return pcm
        except (ValueError,OSError,subprocess.SubprocessError):
            print('Maxim Native unavailable, using previous voice',flush=True)
    clip=Path('clips',hashlib.sha256(text.encode()).hexdigest()+'.pcm')
    if cacheable and clip.exists():
        panel.update(voice='Запись Максима')
        return clip.read_bytes()
    pcm=stage('tts',text.encode())
    panel.update(voice='Руслан')
    if len(pcm)>480000:
        if panel.current.get('multi'):return pcm
        pcm=pcm[:480000]
    if fast:
        if cacheable:perf.cache_put(cachekey,pcm)
        return pcm
    try:
        converted=stage('maxim',pcm)
        panel.update(voice='Максим RVC')
        return converted
    except subprocess.SubprocessError:
        print('RVC unavailable',flush=True)
        return pcm
def read_exact(conn,n):
    buf=bytearray()
    while len(buf)<n:
        chunk=conn.recv(n-len(buf))
        if not chunk:raise EOFError
        buf.extend(chunk)
    return bytes(buf)
def recognize(data,engine,proc=None):
    cmd=[sys.executable,'stream_asr.py']
    try:
        if proc is None:
            return subprocess.check_output(cmd+[engine],input=data,timeout=10).decode()
        result=proc.communicate(input=data,timeout=10)[0]
        if proc.returncode:raise RuntimeError('recognition failed')
        return result.decode()
    except (subprocess.SubprocessError,RuntimeError,OSError,UnicodeError):
        if proc is not None:
            if proc.poll() is None:proc.kill()
            proc.wait()
        if engine=='vosk':raise
        panel.update(asrFallback=panel.ASR[engine],asr=panel.ASR['vosk'])
        return subprocess.check_output(cmd+['vosk'],input=data,timeout=9).decode()

def finish_giga(utterance):
    try:
        text=utterance.finish()
        panel.update(recognition=perf.last)
        return text
    except (OSError,ValueError,RuntimeError,EOFError,KeyError,subprocess.SubprocessError):
        perf.worker.stop('error')
        panel.update(asrFallback=panel.ASR['giga'],asr=panel.ASR['vosk'])
        return recognize(utterance.data,'vosk')
    finally:
        if perf.settings['pressure'] and perf.available()<256:perf.worker.stop('pressure')

def legacy(conn,size):
    if size==0:
        conn.sendall(b'PONG')
        return
    if not 8000<=size<=320000 or size%2:return
    print('receiving',size,flush=True)
    began=time.monotonic()
    data=read_exact(conn,size)
    print('received',size,flush=True)
    panel.timing("input",began)
    t=time.monotonic()
    engine=panel.config['asr']
    panel.update(asr=panel.ASR[engine])
    if engine=='giga':
        utterance=perf.Utterance()
        for i in range(0,len(data),640):utterance.add(data[i:i+640],False)
        text=finish_giga(utterance)
    else:text=recognize(data,engine)
    panel.timing('asr',t)
    before=time.monotonic()
    panel.update(text=text,stage='Ответ')
    phrase,mood=answer(text)
    panel.timing('answer',before)
    before=time.monotonic()
    panel.update(reply=phrase,mood=mood,stage='Озвучка')
    audio=synthesize(phrase)
    panel.timing("tts",before)
    panel.update(stage="Передача")
    before=time.monotonic()
    assert 0<len(audio)<=480000
    conn.sendall(struct.pack('!I16s',len(audio),mood.encode())+audio)
    panel.timing('send',before)
    panel.timing('total',t)
    print('served',mood,len(audio),round(time.monotonic()-t,2),flush=True)
def streaming(conn):
    began=time.monotonic()
    count=0
    # Model loading and decoding overlap the upload. One ASR process at a time.
    engine=panel.config['asr']
    panel.update(asr=panel.ASR[engine])
    utterance=perf.Utterance() if engine=='giga' else None
    buffered=bytearray() if engine=='tiny' else None
    proc=None
    try:
        if not utterance:
            proc=subprocess.Popen([sys.executable,'stream_asr.py',engine],stdin=subprocess.PIPE,
                                  stdout=subprocess.PIPE,bufsize=0)
            os.set_blocking(proc.stdin.fileno(),False)
        packets=opuswire.frames(lambda n:read_exact(conn,n))
        for samples in opuswire.decompress(packets):
            if time.monotonic()-began>25:raise TimeoutError()
            count+=1
            if utterance:utterance.add(samples)
            elif buffered is not None:buffered.extend(samples)
            elif proc.stdin.write(samples) is None:
                if not select.select([], [proc.stdin], [], 4)[1]:raise TimeoutError()
                if proc.stdin.write(samples)!=len(samples):raise BrokenPipeError()
        if count<12:raise ValueError('short input')
        end=time.monotonic()
        panel.timing("input",began)
        text=finish_giga(utterance) if utterance else recognize(buffered,engine,proc)
    finally:
        if proc:
            if proc.poll() is None:proc.kill()
            proc.wait()
            proc.stdin.close()
            proc.stdout.close()
        if utterance and perf.worker.pending:perf.worker.stop('cancel')
    recognized=time.monotonic()
    panel.timing('asr',end)
    respond(conn,text,recognized,end,count)

def respond(conn,text,recognized,end,count):
    panel.update(text=text,stage='Ответ')
    if panel.current.get('multi'):
        return narrate(conn,text,recognized,end)
    phrase,mood=answer(text)
    answered=time.monotonic()
    panel.timing('answer',recognized)
    panel.update(reply=phrase,mood=mood,stage='Озвучка')
    audio=synthesize(phrase)
    if not 0<len(audio)<=480000:raise ValueError('audio length')
    ready=time.monotonic()
    panel.timing('tts',answered)
    panel.update(stage='Передача')
    if 'hardware' in panel.current:conn.sendall(body.frame(panel))
    opuswire.send_audio(conn,audio,mood)
    panel.timing('send',ready)
    panel.timing('total',end)
    print('JTX1' if panel.current.get('typed') else 'JOP2 frames' if "hardware" in panel.current else "JOP1 frames",count,'tail_ms',round((recognized-end)*1000),
          'answer_ms',round((answered-recognized)*1000),'tts_ms',round((ready-answered)*1000),
          'total_ms',round((time.monotonic()-end)*1000),'bytes',len(audio),flush=True)

class Stopped(Exception):pass

def receipt(conn,expected):
    tag=read_exact(conn,4)
    if tag==b'STOP':raise Stopped
    if tag!=expected:raise ConnectionError('invalid audio receipt')
    panel.seen()

def check_cancel(conn):
    if conn.pending() or select.select([conn],[],[],0)[0]:
        receipt(conn,None)

def narrate(conn,text,recognized,end):
    conn.settimeout(35)
    demo=morph.demo(text)
    local=demo or answer(text,local_only=True)
    enabled=morph.active(panel.config['morph'],text)
    timeline=morph.Timeline()
    directions=[]
    cues=[]
    stream=None
    sent=0
    spoken=''
    try:
        if demo:
            panel.update(voice='Максим · Путешествие глаз',demo=True)
            parts=morph.playback()
        elif local:
            phrase,mood=local
            parts=(({'emotion':mood},part) for part in story.chunks(phrase) if part.strip())
        else:
            mode=panel.config['length']
            limit,budget=story.MODES[mode]
            payload,msg,seconds=request_for(text,story.instructions(panel.TECHNICAL,mode,text))
            payload.update(stream=True,stream_options={'include_usage':True},
                           max_tokens=budget+payload['max_tokens']-300)
            panel.update(request=payload,local=False,stage='DeepSeek',lengthMode=mode)
            def make(request):
                return story.Stream(pool,request,{'Authorization':'Bearer '+key,'User-Agent':'JarvisCube/1.0',
                                    'Content-Type':'application/json'},seconds)
            stream=story.chapters(payload,mode,text,make,lambda:check_cancel(conn),panel.update)
            parts=stream
        def output():
            try:
                yield from parts
            except (Stopped,ConnectionError,EOFError):raise
            except Exception as exc:
                panel.update(error=type(exc).__name__)
                print('stream error',type(exc).__name__,flush=True)
                if sent:return
                yield {'emotion':'confused'},'Не удалось получить ответ. Попробуй ещё раз.'
        for meta,part in output():
            if not sent:
                panel.timing('answer',recognized)
                answered=time.monotonic()
                mood=meta.get('emotion')
                if mood not in moods:mood='neutral'
                if not local:
                    try:
                        action,seq=body.validate(text,meta,panel)
                        panel.update(action=action,sequence=seq)
                    except ValueError:
                        panel.update(rejected=True)
                        part='Настройки не изменены. Уточни команду.'
                        mood='confused'
            check_cancel(conn)
            panel.update(stage='Озвучка' if not sent else 'Рассказ',mood=mood,reply=(spoken+part).strip())
            if demo:
                segments=[(meta['clip'],meta['cue'])]
                beats=morph.demo_beats(meta['cue'][0],part)
            else:
                pcm=synthesize(part.strip())
                if not pcm or len(pcm)%2:raise ValueError('bad speech')
                samples=len(pcm)//2
                visual=enabled and not panel.current.get('rejected')
                automatic=not panel.current.get('sequence') and panel.look['speak']==25
                beats=morph.directions(part,samples,automatic) if visual else []
                # Keep the narrator in view for the opening reaction, without
                # moving a late keyword or shortening the gap between scenes.
                lead=22400 if beats and beats[0][0]<8000 and samples>=38400 else 0
                events=timeline.changes(part,samples,lead) if visual else []
                segments=morph.split(pcm,events)
            offset=0
            for audio,cue in segments:
                check_cancel(conn)
                if not sent:
                    panel.timing('tts',answered)
                    conn.sendall(body.frame(panel))
                    panel.timing('firstAudio',end)
                before=time.monotonic()
                keys=morph.beats_for(beats,offset,len(audio)//2,moods)
                offset+=len(audio)//2
                opuswire.send_audio(conn,audio,mood,cue,(moods.index(mood),keys) if keys else None)
                if keys and len(directions)<64:
                    for _,face,fx in keys:
                        if face!=255:directions.append(moods[face])
                        if fx:directions.append(morph.EFFECTS[fx])
                    panel.update(directions=directions[:64])
                if cue is not None:
                    cues.append(morph.NAMES[cue[0]])
                    panel.update(morphs=cues.copy())
                if not sent:panel.timing('send',before)
                sent+=1
                panel.update(segments=sent,stage='Воспроизведение')
                receipt(conn,b'NEXT')
            spoken+=part
            panel.update(spoken=spoken.strip())
            if panel.current.get('rejected'):break
        if not sent:raise ValueError('no audio')
        conn.sendall(bytes(4))
        receipt(conn,b'DONE')
        if not local and not panel.current.get('error'):
            if perf.settings['repeat']:perf.recent.append(spoken[:135])
            history.extend([msg,dict(role='assistant',content=panel.dump(dict(emotion=mood,reply=spoken.strip())))])
            story.trim(history,panel.config['depth'])
    except Stopped:
        panel.update(stopped=True,stage='Остановлено')
    finally:
        if stream:stream.close()
        panel.timing('playbackTotal',end)
        if 'firstAudio' in panel.current['ms']:
            panel.update(ms={**panel.current['ms'],'total':panel.current['ms']['firstAudio']})


def from_keyboard(conn):
    hardware=body.telemetry(read_exact(conn,6))
    text=typed.take()
    if text is None:
        conn.sendall(bytes(1))
        return
    ok=False
    try:
        conn.sendall(bytes([1]))
        panel.update(hardware=hardware,typed=True)
        started=time.monotonic()
        respond(conn,text,started,started,0)
        if panel.current.get('multi'):
            ok=True
            return
        conn.settimeout(23)
        if read_exact(conn,4)!=b'DONE':raise ConnectionError('missing playback receipt')
        ok=True
    finally:
        typed.finish(ok,panel.current.get('spoken',''),panel.current.get('stopped',False))

slots=threading.BoundedSemaphore(5)
turn=threading.Lock()
def session(sock):
    try:
        with sock:
            sock.setsockopt(socket.IPPROTO_TCP,socket.TCP_NODELAY,1)
            sock.settimeout(8)
            with ctx.wrap_socket(sock,server_side=True) as conn:
                while True:
                    conn.settimeout(65)
                    tag=read_exact(conn,4)
                    panel.seen()
                    if tag in (b'JVS1',b'JVT1'):
                        conn.settimeout(5)
                        appearance.sync(conn,read_exact,panel.look)
                        if tag==b'JVT1':conn.sendall(typed.heartbeat())
                        continue
                    if tag==bytes(4):
                        conn.sendall(b'PONG')
                        continue
                    conn.settimeout(18)
                    if not turn.acquire(timeout=3):return
                    try:
                        panel.begin()
                        try:
                            if tag in (b'JOP3',b'JTX2'):panel.update(multi=True)
                            if tag in (b'JTX1',b'JTX2'):from_keyboard(conn)
                            elif tag in (b'JOP1',b'JOP2',b'JOP3'):
                                if tag in (b'JOP2',b'JOP3'):panel.update(hardware=body.telemetry(read_exact(conn,6)))
                                streaming(conn)
                            else:
                                legacy(conn,int.from_bytes(tag,'big'))
                                return
                        finally:
                            panel.finish(sys.exc_info()[1])
                            panel.seen()
                    except InterruptedError:conn.sendall(b'SKIP')
                    finally:turn.release()
    except (EOFError,ConnectionError,ssl.SSLError,TimeoutError):pass
    except Exception as err:print('request failed',type(err).__name__,flush=True)
    finally:slots.release()

if __name__=='__main__':
    panel.start(turn,db,history)
    perf.watchdog(turn,panel.config)
    ctx=ssl.SSLContext(ssl.PROTOCOL_TLS_SERVER)
    ctx.minimum_version=ctx.maximum_version=ssl.TLSVersion.TLSv1_2
    ctx.set_ciphers('PSK-AES128-GCM-SHA256')
    ctx.set_psk_server_callback(lambda identity:device if identity=='cube' else b'')
    with socket.socket() as listener:
        listener.setsockopt(socket.SOL_SOCKET,socket.SO_REUSEADDR,1)
        listener.setsockopt(socket.IPPROTO_TCP,socket.TCP_MAXSEG,1100)
        listener.setsockopt(socket.IPPROTO_TCP,socket.TCP_CONGESTION,b"cubic")
        listener.bind(('',18444))
        listener.listen(4)
        while True:
            sock,_=listener.accept()
            if slots.acquire(blocking=False):
                threading.Thread(target=session,args=(sock,),daemon=True).start()
            else:sock.close()
