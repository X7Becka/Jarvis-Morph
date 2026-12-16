"""Integration test against a private throwaway Unix socket and temporary DB."""
import json,os,sqlite3,socket,sys,tempfile,threading,time
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parents[1]))
import panel
os.chdir(Path(__file__).resolve().parent)
def post(action,data={},key=None):
    raw=panel.dump(data).encode()
    with socket.socket(socket.AF_UNIX) as s:
        s.connect(str(panel.ROOT/'panel.sock'))
        s.sendall(b'POST /api/'+action.encode()+b' HTTP/1.0\r\nHost: 127.0.0.1:18765\r\nAuthorization: Bearer '+(key or panel.sign(panel.token,str(int(time.time())).encode()))+b'\r\nContent-Length: '+str(len(raw)).encode()+b'\r\n\r\n'+raw)
        return s.makefile('rb').read().split(b'\r\n\r\n',1)
def ok(action,data={}):
    code,blob=post(action,data)
    assert b' 200 ' in code,code
    return json.loads(blob)
with tempfile.TemporaryDirectory() as d:
    panel.ROOT=Path(d)
    db=sqlite3.connect(':memory:',check_same_thread=False)
    db.execute('create table facts(id integer primary key,fact text)')
    with sqlite3.connect(panel.ROOT/'panel.db') as old:
        old.execute('create table settings(id integer primary key,value text)')
        old.execute('insert into settings values(1,?)',(panel.dump(dict(asr='vosk',model=panel.DEFAULT['model'],days=7,prompt='Мой исходный промпт')),))
    panel.start(threading.Lock(),db,[dict(role='user',content='old'),dict(role='assistant',content='test')])
    assert b' 403 ' in post('state',key=b'bad')[0]
    panel.begin();panel.update(text='Почему небо голубое?')
    assert ok('state')['live']['text']
    panel.update(local=False,trace='db42c2f4569e40cb8e89c88e2aef0813',request=dict(model=panel.DEFAULT['model'],messages=[dict(role='system',content='Системная инструкция для теста'),dict(role='user',content='Почему небо голубое?')]),reply='Синий свет сильнее рассеивается. Физика, кожаный.',voice='Maxim Native',mood='cool',tokens=289,usage=dict(prompt_tokens=259,completion_tokens=30,total_tokens=289),ms=dict(input=2400,asr=218,answer=1920,tts=542,send=12,total=2692))
    panel.finish()
    assert ok('detail',dict(id=1))['cost']>0
    screen=ok('state')
    original=screen['config']
    opts=screen['perf']['options']
    assert opts['minutes']==10
    for bad in [dict(minutes=0),dict(minutes=121),dict(cache=1),dict(vad=False,early=True)]:
        assert b' 400 ' in post('performance',dict(options=dict(opts,**bad),before=opts))[0]
    new=dict(opts,minutes=5)
    ok('performance',dict(options=new,before=opts))
    assert ok('state',dict(rev=screen['rev']))['perf']['options']==new
    assert b' 412 ' in post('performance',dict(options=new,before=opts))[0]
    ok('performance',dict(options=opts,before=new))
    assert b' 400 ' in post('worker',dict(cmd='load'))[0]
    ok('worker',dict(cmd='flush'))
    custom=dict(screen['look'],frame=1)
    item=ok('theme',dict(name='Пример',look=custom))['themes'][0]
    assert ok('state')['look']==screen['look']
    updated=ok('theme',dict(item,look=dict(custom,cheeks=2)))['themes'][0]
    assert updated['id']!=item['id']
    assert b' 412 ' in post('delete-theme',item)[0]
    assert not ok('delete-theme',updated)['themes']
    v=screen['lookVersion']
    for bad in [dict(scale=151),dict(gap=-1),dict(eye='#000001'),dict(mouth=6),dict(blink=1),dict(idle=26)]:
        assert b' 400 ' in post('look',dict(version=v,look=dict(screen['look'],**bad)))[0]
    changed=ok('look',dict(version=v,look=dict(screen['look'],eye='#ff0000')))
    assert panel.appearance.encode(panel.look)[2:4]==bytes([0,248])
    assert b' 412 ' in post('look',dict(version=v,look=screen['look']))[0]
    ok('look',dict(version=changed['lookVersion'],look=screen['look']))
    assert ok('state')['config']==original
    assert original['asr']=='vosk'
    assert ok('state')['presets']==[dict(id=original['preset'],name='Джарвис',prompt='Мой исходный промпт')]
    def current(**changes):return dict(ok('state')['config'],**changes)
    assert original['effort']=='off'
    assert original['depth']==32 and original['length']=='auto'
    for mode,n in [('short',4),('detail',16),('story',100),('auto',32)]:
        c=ok('settings',current(length=mode,depth=n))['config']
        assert c['length']==mode and c['depth']==n
    assert b' 400 ' in post('settings',current(depth=101))[0]
    assert b' 400 ' in post('settings',current(length='invalid'))[0]
    for effort in ('low','high','max','off'):
        saved=ok('settings',current(effort=effort))
        assert saved['config']['effort']==ok('state')['config']['effort']==effort
        assert json.loads(panel.store.execute('select value from settings where id=1').fetchone()[0])['effort']==effort
        old=current()
        del old['effort']
        assert ok('settings',old)['config']['effort']==effort
    assert b' 400 ' in post('settings',current(effort='invalid'))[0]
    blank=ok('settings',current(prompt='',preset=None,name='Пустой'))
    assert blank['config']['prompt']=='' and 'winking' in ok('state')['technical']
    ok('settings',current(preset=original['preset'],prompt=original['prompt']))
    ok('delete-preset',current(preset=blank['selected']))
    long_prompt='Я'*29999+'🤖'
    test=ok('settings',current(preset=None,name='Тест',prompt=long_prompt,activate=False))
    assert ok('state')['presets'][-1]['prompt']==long_prompt
    assert b' 400 ' in post('settings',current(preset=test['selected'],prompt=long_prompt+'!'))[0]
    assert ok('state')['presets'][-1]['prompt']==long_prompt
    key=test['selected']
    assert test['config']['prompt']==original['prompt']
    assert b' 412 ' in post('settings',original)[0]
    assert b' 400 ' in post('settings',current(preset=None,name='тест'))[0]
    ok('settings',current(preset=key,name='Другой',prompt='Правка'))
    assert ok('state')['config']['prompt']=='Правка'
    assert b' 400 ' in post('delete-preset',current())[0]
    ok('settings',current(preset=original['preset'],prompt=original['prompt']))
    ok('delete-preset',current(preset=key))
    assert len(ok('state')['presets'])==1
    assert panel.store.execute('select prompt from presets').fetchone()[0]==original['prompt']
    for engine in ('tiny','giga','vosk'):
        ok('settings',current(asr=engine))
        assert ok('state')['config']['asr']==engine
    assert b' 400 ' in post('settings',current(asr='bad'))[0]
    ultra='deepseek/deepseek-v4.1-flash-ultrafast'
    assert ultra in ok('state')['models']
    ok('settings',current(model=ultra))
    assert ok('state')['config']['model']==ultra
    ok('settings',current(model=original['model']))
    assert b' 400 ' in post('settings',current(model='bad'))[0]
    ok('fact',dict(text='Факт'))
    fact=ok('memory')['facts'][0]
    ok('forget',dict(id=fact['id'],before=fact['text']))
    assert not ok('memory')['facts']
    panel.seen()
    if '--ui' in sys.argv:
        Path(sys.argv[-1]).write_text(d);time.sleep(240)
    ok('clear-context');assert not ok('memory')['context']
    ok('settings',current(days=0))
    assert not ok('state')['rows']
    panel.begin();panel.update(text='hidden');panel.finish()
    assert not ok('state')['rows']
    print('Panel checks OK')
