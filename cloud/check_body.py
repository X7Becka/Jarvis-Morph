import body,appearance,struct
from types import SimpleNamespace
p=SimpleNamespace(look=appearance.DEFAULT.copy(),themes=lambda:[],current={},look_version='test',MOODS=['happy','loving','winking'])
def mutate(k,d):
    assert k=='look'
    p.look=d['look']
p.mutate=mutate
for adc,level in [(0,None),(1970,0),(2062,20),(2200,50),(2430,100),(4095,None)]:
    assert body.telemetry(struct.pack('!bHBBB',-62,adc,1,3,100))['заряд %']==level
for t,a in [('какая яркость',dict(brightness=10)),('не меняй цвет глаз',dict(eye='#113388')),('поставь громкость',dict(volume=10)),('сделай яркость',dict(brightness=False)),('включи тему',dict(theme='unknown')),('смени цвет глаз',dict(eye='#000000')),('включи звук',dict(shell='x'))]:
    try:body.validate(t,{'set':a},p)
    except ValueError:continue
    raise AssertionError(t)
assert len(body.frame(p))==30 and body.frame(p)[26:]==bytes([255]*4)
for name in body.BUILTINS:
    a,seq=body.validate('включи тему '+name,{'set':dict(theme=name),'then':['loving','winking','happy']},p)
    p.current.update(action=a,sequence=seq)
    assert body.frame(p)==appearance.encode(body.themes(p)[name])+bytes([255,255,1,2])
a,seq=body.validate('поставь громкость три яркость пятьдесят и синий цвет глаз',{'set':dict(brightness=50,volume=3,eye='#0000ff')},p)
p.current.update(action=a,sequence=seq)
assert body.frame(p)[26:]==bytes([3,50,255,255]) and p.look['eye']=='#0000ff'
print('Body tests OK')
