"""Segment streamed JSON replies without speaking JSON syntax or losing word boundaries."""
import json,queue,re,threading,urllib3
MODES={'short':(135,500),'detail':(2000,2400),'story':(20000,17000),'auto':(20000,17000)}
RULES={
 'short':'Обычный разговор. Ответь кратко, ориентир 135 символов. Закончи мысль.',
 'detail':'Подробный ответ до 2000 символов. Раскрой тему, заверши выводом.',
 'story':'Для сказки или рассказа создай полноценное произведение до 20000 символов с завязкой, развитием и концовкой. Для других запросов ответь по существу.',
 'auto':'Сам выбери длину. Для обычной беседы отвечай кратко, ориентир 135 символов. Для подробного объяснения до 2000 символов. Для сказки или рассказа до 20000 символов, с развитием и концовкой.'}
def instructions(base,mode,text=''):
    extra=RULES[mode]
    return (base.replace(' до 135 символов','')+' Сначала запиши emotion и при необходимости then и set, последним полем reply. '
            'Правило длины ниже заменяет ограничения длины и количества предложений в характере. Сохрани остальные инструкции и стиль. '+extra)

def chunks(text,final=True):
    # A boundary is emitted only after its following whitespace has arrived.
    while text:
        match=re.search(r'[.!?…]+[»”"’)]*(?=\s)',text[:121])
        if match and match.end()<=120:
            n=match.end()
        elif len(text)>120:
            pos=[m.end() for m in re.finditer(r'[,;:—](?=\s)',text[:121]) if m.end()>=55]
            n=pos[-1] if pos else max(text.rfind(' ',0,121),text.rfind('\n',0,121))
            if n<=0:n=120
        elif final:n=len(text)
        else:return
        yield text[:n]
        text=text[n:]
        # Keep whitespace in the accumulated text, including across SSE deltas.
        if not text.strip():
            if final and text:yield text
            return

def partial(raw):
    m=re.search(r'"reply"\s*:\s*"',raw)
    if not m:return {},''
    prefix=raw[:m.end()]
    try:meta=json.loads(prefix+'"}')
    except ValueError:return {},''
    tail=raw[m.end()-1:]
    try:return meta,json.JSONDecoder(strict=False).raw_decode(tail)[0]
    except ValueError:pass
    # Don't expose incomplete escapes or half of a surrogate pair.
    for i in range(7):
        try:
            value=json.loads(tail[:len(tail)-i]+'"',strict=False)
            if value and 0xd800<=ord(value[-1])<=0xdbff:value=value[:-1]
            return meta,value
        except ValueError:continue
    return meta,''

class Stream:
    def __init__(self,pool,payload,headers,seconds):
        self.complete=''
        self.items=queue.Queue()
        self.closed=threading.Event()
        self.thread=threading.Thread(target=self.read,args=(pool,payload,headers,seconds),daemon=True)
        self.thread.start()
    def read(self,pool,payload,headers,seconds):
        res=None
        try:
            res=pool.request('POST','/provider/v1/chat/completions',body=json.dumps(payload,ensure_ascii=False).encode(),
                headers=headers,timeout=urllib3.Timeout(connect=5,read=seconds),pool_timeout=6,redirect=False,preload_content=False)
            self.items.put(('trace',res.headers.get('x-trace-id')))
            if res.status!=200:raise RuntimeError('HTTP '+str(res.status))
            plain='response_format' not in payload
            reason=None
            raw=''
            if plain:
                raw='{"emotion":"happy","reply":"'
                self.items.put(('text',raw))
            for line in res:
                if self.closed.is_set():return
                if not line.startswith(b'data:'):continue
                data=line[5:].strip()
                if data==b'[DONE]':break
                obj=json.loads(data)
                if obj.get('usage'):self.items.put(('usage',obj['usage']))
                for choice in obj.get('choices',[]):
                    delta=choice.get('delta',{}).get('content')
                    if delta:
                        if plain:delta=json.dumps(delta,ensure_ascii=False)[1:-1]
                        raw+=delta
                        self.items.put(('text',delta))
                    reason=choice.get('finish_reason') or reason
            if plain:
                raw+='"}'
                self.items.put(('text','"}'))
            if reason=='stop':
                self.complete=json.loads(raw,strict=False)['reply']
            self.items.put(('end',reason))
        except Exception as exc:self.items.put(('exception',exc))
        finally:
            if res is not None:
                res.close()
                res.release_conn()
    def get(self,check):
        while True:
            check()
            try:return self.items.get(timeout=.15)
            except queue.Empty:pass

def segments(stream,limit,check,update):
    raw='';emitted=0;last=0
    while True:
        kind,value=stream.get(check)
        if kind=='exception':raise value
        if kind=='trace':update(trace=value)
        if kind=='usage':update(usage=value,tokens=value.get('total_tokens'))
        if kind=='end':break
        if kind!='text':continue
        raw+=value
        if len(raw)>100000:raise ValueError('oversized response')
        if len(raw)-last<32 and not re.search(r'[.!?…]\s',raw[-5:]):continue
        last=len(raw)
        meta,text=partial(raw)
        if len(text)<136 and limit==135:continue
        for part in chunks(text[emitted:limit],False):
            emitted+=len(part)
            if part.strip():yield meta,part
        if len(text)>limit and limit>135:
            update(limited=True)
            return
    update(response=raw)
    try:reply=json.loads(raw,strict=False)
    except ValueError:
        if value!='length':raise
        reply,text=partial(raw)
        reply['reply']=text
    if value=='length':update(limited=True)
    full=reply['reply']
    if not full.strip():raise ValueError('empty response')
    if limit>135 and len(full)>limit:
        full=full[:limit]
        update(limited=True)
        if emitted<len(full):full=full[:emitted]+full[emitted:].rsplit(' ',1)[0]
    for part in chunks(full[emitted:]):
        if part.strip():yield reply,part

HISTORY_CHARS=60000
DEPTHS=(4,8,16,32,64,100)
def trim(history,depth):
    del history[:-2*depth]
    size=sum(len(m['content']) for m in history)
    while size>HISTORY_CHARS and history:
        size-=sum(len(m['content']) for m in history[:2])
        del history[:2]

def long_story(mode,text):
    return mode in ('auto','story') and bool(
        re.search(r'сказ[коч]|скажк|рассказ|истори',text,re.I) and
        re.search(r'длинн|большую|долгую|огромн',text,re.I) and
        not re.search(r'\b(?:не|коротк\w*|кратк\w*)\b',text,re.I))

def chapter_end(text):
    # Reserve room for the ending even when the model overshoots a chapter.
    boundary=re.search(r'[.!?…]+[»”"’)]*(?=\s)',text[1700:2200])
    if boundary:return 1700+boundary.end()
    if len(text)<2200:return None
    return next((m.end() for m in re.finditer(r'\s+',text[2200:2300])),0)+2200

def chapters(payload,mode,text,make,check,update):
    """Keep only one chapter ahead. Stop issuing requests when playback stops."""
    many=long_story(mode,text)
    limit=MODES[mode][0]
    book='';usage={};traces=[];active=[];incoming=None
    def open_part(index,previous):
        room=limit-len(previous)
        last=index==7 or room<3600
        request=payload.copy()
        if many:
            instruction=('Пиши только текущую часть одной непрерывной сказки. Не печатай заголовки, номера глав или комментарии. '
                         'Не повторяй ранее рассказанное. Не обращайся к слушателю между частями. '
                         f'Часть {index}. '
                         +('Это финал. Сразу перейди к развязке и закончи сказку за 8–12 предложений. Последняя фраза — Вот и сказке конец!' if last else
                           'Объём части около 1800 символов. Продвигай сюжет. Оставь действие незавершённым для следующей части, без слов про продолжение.'))
            request.pop('response_format',None)
            messages=payload['messages'].copy()
            base=messages[0]['content'].rsplit('Корпус — настольный кубик ESP32-S3',1)[0]
            base+='\nОтвет — только сам текст сказки на русском языке без JSON, разметки, вступлений и служебных полей. Для этой истории ограничения на краткость, количество предложений и длину в характере отменены. Сохрани стиль и персонажей. '
            for j,item in enumerate(messages):
                if item['role']=='assistant':
                    try:messages[j]=dict(role='assistant',content=json.loads(item['content'])['reply'])
                    except (ValueError,TypeError,KeyError):pass
            if previous:
                messages.extend([dict(role='assistant',content=previous),
                                 dict(role='user',content='Продолжай эту же сказку с последнего события.')])
            messages[0]=dict(role='system',content=base+instruction)
            request.update(messages=messages,max_tokens=min(payload['max_tokens'],4800+max(0,payload['max_tokens']-17000)))
        feed=make(request)
        active.append(feed)
        return feed,last,request
    def report(**data):
        if 'trace' in data:
            traces.append(data['trace'])
            data.update(trace=traces[0],traces=traces.copy())
        if 'usage' in data:
            for k,v in data['usage'].items():
                if type(v)==int:usage[k]=usage.get(k,0)+v
            data.update(usage=usage.copy(),tokens=usage.get('total_tokens'))
        if many:data.pop('response',None)
        if data:update(**data)
    try:
        for i in range(1,8):
            stream,last,req=incoming or open_part(i,book)
            if i==1:update(request=req)
            incoming=None
            chapter='';cut=False
            update(chapter=i)
            for meta,part in segments(stream,limit-len(book),check,report):
                if cut:continue
                if many and not last:
                    boundary=chapter_end(chapter+part)
                    if boundary is not None:
                        cut=True
                        part=part[:max(0,boundary-len(chapter))]
                        if not part.strip():continue
                if not chapter and book:part='\n\n'+part.lstrip()
                chapter+=part
                if len(book)+len(chapter)>limit:
                    update(limited=True)
                    return
                yield meta,part
                if many and not last and not incoming and stream.complete:
                    final=('\n\n' if book else '')+stream.complete.lstrip()
                    final=final[:chapter_end(final)]
                    if len(chapter)>=len(final)*.65 and len(book)+len(final)<limit-400:
                        check()
                        incoming=open_part(i+1,book+final)
            book+=chapter
            if many:update(response=json.dumps(dict(emotion=meta.get('emotion'),reply=book),ensure_ascii=False))
            if not many or last or len(book)>=limit-400:break
    finally:
        for stream in active:stream.closed.set()
