import story,json
from types import SimpleNamespace
for n in (1,5,32,101):
    for text in ['Раз. Два! «Три?»\nЧетыре.','Длинная фраза, '*26+'конец!','Робот сказал: "Привет". '+'Там лес. '*80+'Конец.','путь \\ и "слова" 😀 '*60+'Вот и всё.','А'*800+'!']:
        raw=json.dumps(dict(emotion='happy',reply=text),ensure_ascii=n!=5)
        events=iter([('text',raw[i:i+n]) for i in range(0,len(raw),n)]+[('end','stop')])
        stream=SimpleNamespace(get=lambda check:next(events))
        parts=list(story.segments(stream,20000,None,lambda **kw:None))
        assert all(m['emotion']=='happy' and len(x)<=120 for m,x in parts)
        assert ''.join(x for _,x in parts)==text
history=[dict(content='тест') for i in range(220)]
story.trim(history,100)
assert len(history)==200
story.trim(history,32)
assert len(history)==64
history.extend([dict(content='я'*19999)]*4)
story.trim(history,32)
assert len(history)==2
print('Stream and history OK')
