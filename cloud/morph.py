"""Plan morph cues once per speech fragment. All positions are in PCM16 samples."""
import json,re
from pathlib import Path
BASE=Path(__file__).with_name('morph_demo')
STORY=json.loads((BASE/'story.json').read_text())
NAMES=('Глаза','Кораблик','Тучка','Кит','Птица','Сердце')
ATLAS=json.loads((BASE.parent/'atlas.json').read_text())
NAMES+=tuple(ATLAS['names'])
# The demo starts each illustrated sentence with the narrator's face.
TRAVEL=57
SCORE=((0,0,45),)+tuple((i,110,TRAVEL) for i in range(1,6))+((0,0,45),)
PATTERNS=[
    r'корабл\w*|кораб[её]л\w*|корабль|парус\w*|лодк\w*|лодоч\w*|яхт\w*|мор(?:е|я|ю|ем|ях|ей)|океан\w*',
    r'туч(?:а|и|у|е|ей|ами|ах|ка|ки|ку|ке|кой|ек|ками|ках)?|облак\w*|облачк\w*|гроз(?:а|у|ы|ой|е)|дожд(?:ь|ик\w*|я|ём|ем|и|ю|ей|е)',
    r'кит(?:а|у|ом|е|ы|ов|ам|ами|ах|ёнок|енок|ёнка|енка)?',
    r'птиц\w*|птич\w*|чайк\w*|ласточк\w*|вороб(?:ей|ьи|ья)|голуб(?:ь|и|я|ем)|ор[её]л',
    r'сердц\w*|сердечк\w*|люб(?:овь|ви|овью|лю|им|ишь|ит|ят|ить)'
]
WORDS=re.compile(r'\b(?:'+'|'.join(f'(?P<s{i}>{p})' for i,p in enumerate(PATTERNS,1))+r')\b',re.I)
def subjects(line):
    tokens=list(re.finditer(r'\w+',line.lower().replace('ё','е')))
    def word(n):
        return tokens[n].group() if 0<=n<len(tokens) else ''
    i=0
    while i<len(tokens):
        token=tokens[i]
        key=word(i)
        shape=None
        used=1
        # The verb "ели" is also a plural form of "ель".
        if key=='ели' and (word(i-1) in {'мы','они','вы','и','дети','все','звери'} or word(i+1)=='и'):
            i+=1
            continue
        if word(i+1) and re.fullmatch(r'[\s‐‑–—-]+',line[token.end():tokens[i+1].start()]):
            pair=key+' '+word(i+1)
            shape=ATLAS['words'].get(pair)
            if re.fullmatch(r'черепаш\w* [оу]стров\w*',pair):shape=251
            if shape:used=2
        if not shape:shape=ATLAS['words'].get(key)
        if shape in (121,252) and word(i+1) in ('на','с','со') and word(i+2):
            other=ATLAS['words'].get(word(i+2))
            if {other,shape}=={121,252} and re.fullmatch(r'[а-яё\s]+',line[token.end():tokens[i+2].start()],re.I):
                shape=252;used=3
        if not shape:
            match=WORDS.fullmatch(key)
            if match:shape=int(match.lastgroup[1:])
        if shape:yield token.start(),shape
        i+=used

def demo(text):
    return bool(re.fullmatch(r'(?:джарвис[, ]+)?(?:(?:включи|покажи|расскажи|запусти)\s+)?(?:сказку\s+)?(?:путешествие глаз|демо превращений)',text.lower().strip(' .!?').replace('«','').replace('»','')))
def travel_samples(units):
    # Match Morph::travelMs, expressed in 16 kHz PCM samples.
    return ((units*1000+19)//39)*16

# Times in PCM samples. Return is automatic in the firmware after HOLD.
HOLD=3*16000
RETURN=((850*50+19)//39)*16
FACE=8*16000
GUARD=180*16  # USB/LCD task scheduling and audio-header rounding
GAP=travel_samples(TRAVEL)+HOLD+RETURN+FACE+GUARD

def playback():
    for i,(_,line) in enumerate(STORY):
        data=(BASE/f'{i}.pcm').read_bytes()+bytes(22400)
        # Keep the original voice speed. Only extend the pauses for the
        # choreographed demonstration, so each pose can finish its action.
        target,delay,units=SCORE[i]
        if target:
            needed=delay*320+travel_samples(units)+HOLD+RETURN+GUARD
            if SCORE[i+1][0]:needed+=max(0,FACE-SCORE[i+1][1]*320)
            data=data.ljust(needed*2,b'\0')
        if not 0<len(data)<=480000 or len(data)%2:raise ValueError('bad demo recording')
        yield dict(emotion='neutral',clip=data,cue=SCORE[i]),(' ' if i else '')+line
def active(mode,text):
    return mode=='auto' or (mode=='stories' and re.search(r'сказ[коч]|скажк|рассказ|истори|повест|приключен',text,re.I) is not None)

BACKGROUND={116,117,120,121,132,134,135,136,137,146,147,152,153,154,166,167,169,170}
def priority(i):
    if i>=251:return 4
    if i in BACKGROUND:return 0
    if i in (3,4) or 6<=i<=115:return 3
    return 1

class Timeline:
    def __init__(self):
        self.cursor=0
        self.ready=0
        self.last=0
        self.repeat_at=0

    def changes(self,line,samples,lead=0):
        begin=self.cursor
        self.cursor+=samples
        candidates=[]
        for pos,shape in subjects(line):
            at=begin+max(lead,samples*pos//len(line)-8000)
            if at>=self.ready and (shape!=self.last or at>=self.repeat_at):
                candidates.append((at,shape))
        events=[]
        for j,(at,shape) in enumerate(candidates):
            if at<self.ready or (shape==self.last and at<self.repeat_at):continue
            # Look ahead inside the same utterance, never queue skipped
            # objects for a later sentence. Prefer a named subject to scenery.
            if any(priority(n)>priority(shape) and (n!=self.last or t>=self.repeat_at) for t,n in candidates[j+1:] if t-at<48000):
                continue
            events.append((at-begin,shape))
            self.ready=at+GAP
            self.last=shape
            # Let a recurring protagonist reappear, but not every sentence.
            self.repeat_at=at+2*GAP
        return events

def split(audio,events):
    # Apply the 15 second transport limit after planning the entire utterance.
    for segment,cue in _segments(audio,events):
        for i in range(0,len(segment),480000):
            yield segment[i:i+480000],cue if i==0 else None

def _segments(audio,events):
    # Cut only when a second cue or a long lead-in needs another header.
    offset=0
    if not events:
        yield audio,None
        return
    if events[0][0]>255*320:
        offset=events[0][0]
        yield audio[:offset*2],None
    for i,(pos,shape) in enumerate(events):
        end=events[i+1][0] if i+1<len(events) else len(audio)//2
        duration=TRAVEL if shape else 38
        yield audio[offset*2:end*2],(shape,(pos-offset)//320,duration)
        offset=end

# Reaction names stay independent of the order of the firmware enum.
# Background identifiers mirror Atmosphere::Kind in src/atmosphere.h.
EFFECTS=('','Дождь','Волны','Искры','Снег','Звёзды','Листья','Пузырьки','Сердечки','Ноты','Лепестки','Светлячки')
REACTIONS=[
    ('shocked',r'испуга\w*|перепуга\w*|вздрог\w*|страшно|страха|ужас\w*|зарычал\w*'),
    ('surprised',r'вдруг|внезапно|удив\w*|неожиданно|изум\w*|ух ты|вот это да'),
    ('curious',r'прислуш\w*|любопыт\w*|загадоч\w*|интересно|тайн\w*|заглян\w*'),
    ('thinking',r'задума\w*|размышля\w*|подумал\w*|почему'),
    ('sad',r'загруст\w*|груст\w*|заплака\w*|печал\w*|одиноко|расплака\w*|слезы'),
    ('angry',r'рассерди\w*|разозли\w*|злил\w*|гнев\w*'),
    ('laughing',r'захохот\w*|засмея\w*|рассмея\w*|хохота\w*|смеял\w*|смешно'),
    ('happy',r'улыб\w*|радост\w*|обрадова\w*|засия\w*|радова\w*|весело|счастлив\w*'),
    ('excited',r'ура|побед\w*|восторг\w*|получилось'),
    ('loving',r'обня\w*|обним\w*|люблю|нежно|поцелова\w*'),
    ('sleepy',r'зевнул\w*|засыпа\w*|уснул\w*|заснул\w*|спокойной ночи|дрема\w*'),
    ('relaxed',r'успокои\w*|выдохнул\w*|облегчени\w*|спокойно|умиротвор\w*')
]
FEEL=re.compile(r'\b(?:'+'|'.join(f'(?P<{name}>{pattern})' for name,pattern in REACTIONS)+r')\b')
AMBIENCE={
    **dict.fromkeys((2,140,141),1),**dict.fromkeys((1,134,135,136,212,213,251),2),
    **dict.fromkeys((86,133,142,181,253),3),**dict.fromkeys((111,112,138,205),4),
    **dict.fromkeys((*range(147,153),*range(155,160),89,90,91,209),5),
    **dict.fromkeys((116,117,118,120,121,122,252),6),
    **dict.fromkeys((3,*range(66,82),137,174),7),
    5:8,247:8,248:9,249:9,**dict.fromkeys(range(124,129),10)
}
SKY=re.compile(r'\b(ливн\w*|ливень|морос\w*|дождлив\w*|снеж\w*|заснеж\w*|звезд\w*|светляч\w*|светляк|искр\w*|огнен\w*|пузыр\w*|мелоди\w*|лепест\w*)\b')
def directions(line,samples,allow_emotion=True):
    """Sparse visual beats in sample coordinates, without splitting Opus."""
    text=line.lower().replace('ё','е')
    events=[]
    if allow_emotion:
        for m in FEEL.finditer(text):
            if re.search(r'\b(?:не|ни)\s+$',text[:m.start()]):continue
            events.append((m.start(),m.lastgroup,0))
    for pos,shape in subjects(text):
        if shape in AMBIENCE:events.append((pos,None,AMBIENCE[shape]))
    for m in SKY.finditer(text):
        word=m[0]
        fx=next((k for stem,k in [('снеж',4),('заснеж',4),('звезд',5),('светля',11),
                 ('искр',3),('огнен',3),('пузыр',7),('мелоди',9),('лепест',10)] if word.startswith(stem)),1)
        events.append((m.start(),None,fx))
    beats=[]
    for pos,emotion,fx in sorted(events,key=lambda e:e[0]):
        when=max(0,samples*pos//max(1,len(text))-4800)
        if beats and when-beats[-1][0]<24000:
            t,prev,layer=beats[-1]
            beats[-1]=(t,prev or emotion,layer or fx)
        else:beats.append((when,emotion,fx))
    return beats

def beats_for(beats,offset,size,moods):
    result=[]
    for t,name,fx in beats:
        if offset<=t<offset+size:
            result.append(((t-offset)//1600,moods.index(name) if name else 255,fx))
    if len(result)>3:result=[result[0],result[len(result)//2],result[-1]]
    return result


# Keep the introductory expression visible before the picture in the demo.
DEMO_FACE=('curious','happy','thinking','surprised','excited','loving','winking')
def demo_beats(scene,line):
    effect=AMBIENCE.get(scene,0)
    if not scene and 'Закрой' in line:return [(0,'curious',2)]
    return [(0,DEMO_FACE[scene] if scene else 'winking',effect)]
