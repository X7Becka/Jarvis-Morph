"""JOP2 control frame. Hardware actions are scoped to one voice request."""
import json,re,struct
from pathlib import Path
import appearance

BUILTINS=json.loads(Path(__file__).with_name('themes.json').read_text())
INSTRUCTIONS=(
 'Корпус — настольный кубик ESP32-S3 с экраном 240×240, глазами, микрофоном, динамиком, кнопками, аккумулятором и Wi-Fi. '
 'Используй только актуальные показания из данных кубика. null означает «неизвестно». Процент заряда приблизительный. '
 'При слабом сигнале или низком заряде без зарядки уместна обеспокоенная эмоция. '
 'Верни JSON с reply (непустая строка без разметки до 135 символов) и emotion (выражение глаз). '
 'Для подмигивания используй winking, для сердечек loving, для улыбки happy. '
 'Можно добавить поле then — массив ещё из 1–2 разных эмоций по порядку в течение реплики. '
 'Только по явной команде в текущем сообщении добавь объект set с нужными изменениями. '
 'Ключи volume (целое 0–9), brightness (целое 5–100, проценты), eye (цвет #RRGGBB), theme (точное имя темы). '
 'При вопросе о состоянии не меняй настройки. Не повторяй прошлые команды. '
 'Если данных кубика нет, управление настройками и последовательности недоступны. Допустимые значения emotion и then: ')
def telemetry(data):
    signal,adc,charge,volume,light=struct.unpack('!bHBBB',data)
    if charge>1 or volume>9 or not 5<=light<=100:raise ValueError('bad telemetry')
    level=max(0,min(100,(adc-1970)*100//460)) if 1700<=adc<=2700 else None
    return {'Wi-Fi дБм':signal if -127<=signal<0 else None,'заряд %':level,
            'сигнал зарядки':bool(charge),'громкость':volume,'яркость %':light}
def themes(panel):
    result={name:{**appearance.DEFAULT,**style} for name,style in BUILTINS.items()}
    result.update({item['name']:item['look'] for item in panel.themes()})
    return result
def context(panel):
    choices=themes(panel)
    active=next((k for k,v in choices.items() if v==panel.look),'Индивидуальные настройки')
    return {'оформление':active,**panel.current['hardware'],'цвет глаз':panel.look['eye'],
            'темы':list(choices),'эмоции при речи':panel.look['speak']==25}
targets={'volume':r'громк|громче|тише|потише|прибавь звук|убавь звук|звук|беззвуч',
         'brightness':r'ярк|тускл|подсвет|потемнее|светлее',
         'eye':r'глаз|цвет|зрачк|перекрас','theme':r'тем[ауые]|оформлен|стил[ья]'}
def validate(text,reply,panel):
    extra=reply.get('then',[])
    if not isinstance(extra,list):extra=[]
    seq=[x for x in extra if x in panel.MOODS][:2]
    action=reply.get('set')
    if not action:return {},seq
    if not isinstance(action,dict):raise ValueError
    t=text.lower().replace('ё','е')
    if re.search(r'\b(не|нельзя|какая|какой|какие|сколько|какую|какова|покажи текущ|скажи текущ)\b',t):raise ValueError
    if not re.search(r'сделай|поставь|установи|включи|выключи|переключи|смени|измени|поменяй|задай|прибавь|убавь|увеличь|уменьши|подними|снизь|выбери|примени|перекрас|хочу|давай|верни|настрой|выстав|^(?:джарвис[, ]+)?(?:громк|громче|тише|потише|ярк|тускл|тема |цвет глаз |подсветк)',t):raise ValueError
    for k,v in action.items():
        if k not in targets or not re.search(targets[k],t):raise ValueError
        if k=='volume' and (type(v)!=int or not 0<=v<=9):raise ValueError
        if k=='brightness' and (type(v)!=int or not 5<=v<=100):raise ValueError
        if k=='eye' and (not isinstance(v,str) or not re.fullmatch('#[0-9a-fA-F]{6}',v)):raise ValueError
        if k=='theme' and (not isinstance(v,str) or v not in themes(panel)):raise ValueError
    style=themes(panel)[action['theme']].copy() if 'theme' in action else panel.look.copy()
    if 'eye' in action:style['eye']=action['eye']
    appearance.encode(style)
    return action,seq
def frame(panel):
    a=panel.current.get('action',{})
    style=themes(panel)[a['theme']].copy() if 'theme' in a else panel.look.copy()
    if 'eye' in a:style['eye']=a['eye']
    if style!=panel.look:panel.mutate('look',dict(version=panel.look_version,look=style))
    seq=[panel.MOODS.index(x) for x in panel.current.get('sequence',[])]
    return appearance.encode(style)+bytes([a.get('volume',255),a.get('brightness',255)]+(seq+[255,255])[:2])
