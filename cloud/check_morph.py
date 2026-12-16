import morph,opuswire,struct
assert morph.demo('Путешествие глаз!') and morph.demo('Расскажи сказку «Путешествие глаз».')
assert not morph.demo('Как показать путешествие глаз?')
assert morph.active('stories','Расскажи историю') and not morph.active('off','сказка')
assert not morph.Timeline().changes('Китай',32000)
assert len(morph.NAMES)==255
def names(text):
    return [morph.NAMES[i] for _,i in morph.subjects(text)]
assert names('Летучая мышь и Баба-яга встретили волка, лису и Колобка.')==['Летучая мышь','Ведьма','Волк','Лиса','Колобок']
assert names('Мороженое')==['Мороженое']
assert names('Змей Горыныч и золотая рыбка')==['Дракон','Золотая рыбка']
for i,name in enumerate(morph.NAMES[1:],1):
    assert names(name)==[name],(i,name,names(name))

for phrase in ['Черепаший остров','на черепашьем острове','остров-черепаха','черепаший устров']:
    assert names(phrase)==['Черепаший остров']
assert names('остров')==['Остров']
assert names('Листья на ветке')==names('Веточка с листьями')==['Ветка']
assert names('Они ели и пили. Сказка.')==[]
assert names('Жар-птица и карета')==['Жар птица','Карета']
assert morph.Timeline().changes('В море нырнул огромный кит.',31038)[0][1]==3
assert morph.Timeline().changes('В море штиль.',31038)[0][1]==136
timeline=morph.Timeline()
assert timeline.changes('Волк, лиса, медведь.',32000)==[(0,6)]
assert not timeline.changes('Дракон',morph.GAP-32000)
assert timeline.changes('Черепаший остров',64000)==[(0,251)]
assert not timeline.changes('А дальше',16000)
audio=bytes(640000)
events=morph.Timeline().changes('Волк. Далеко бежала лиса, на горизонте виднелся дракон.',len(audio)//2)
assert len(events)>1 and all(b[0]-a[0]>=morph.GAP for a,b in zip(events,events[1:]))
for e in [events,[],[(90000,1),(190000,2)]]:
    assert b''.join(p for p,_ in morph.split(audio,e))==audio
    blocks=list(morph.split(audio,e))
    assert all(0<len(p)<=480000 for p,_ in blocks)
    assert [c[0] for _,c in blocks if c]==[n for _,n in e]
clips=list(morph.playback())
assert [m['cue'][0] for m,_ in clips]==[0,1,2,3,4,5,0]
class Wire:
    def __init__(self):self.data=bytearray()
    def sendall(self,p):self.data.extend(p)
for cue in [None,*morph.SCORE,(254,5,45)]:
    wire=Wire()
    opuswire.send_audio(wire,audio[:6400],'neutral',cue)
    assert wire.data[:20]==struct.pack('!I16s',3200,b'neutral'.ljust(12,b'\0')+(b'M'+bytes(cue) if cue else b''))
print('Morph OK',sum(len(m['clip']) for m,_ in clips)/32000,'s')
for length in (4800,9600,16000,32000,64000):
    block,cue=next(morph.split(bytes(length*2),[(0,6)]))
    assert morph.travel_samples(cue[2])==1462*16
assert morph.GAP>=16*(1462+3000+1090+8000)
t=morph.Timeline()
assert t.changes('Волк',morph.GAP)==[(0,6)]
assert not t.changes('Волк',morph.GAP)
assert t.changes('Волк',morph.GAP)==[(0,6)]
assert not t.changes('Так и случилось.',64000)
assert t.changes('Лиса',32000)==[(0,7)]
assert len(morph.Timeline().changes('Кит. Дракон. Облако. Остров.',16000*10))==1
assert morph.RETURN==1090*16 and morph.FACE==8000*16
for (a,_),(b,_) in zip(clips[1:5],clips[2:6]):
    assert len(a['clip'])//2+320*(b['cue'][1]-a['cue'][1])>=morph.GAP
for meta,_ in clips[1:]:
    target,delay,units=meta['cue']
    assert len(meta['clip'])//2>=320*delay+morph.travel_samples(units)+(morph.HOLD+morph.RETURN+morph.GUARD if target else 0)

import panel
assert not morph.directions('Он не испугался.',64000)
assert morph.directions('Вдруг дождь',48000)==[(0,'surprised',1)]
assert morph.directions('Вдруг дождь',48000,False)==[(48000*6//11-4800,None,1)]
assert morph.directions('Дракон',64000)==[(0,None,3)]
assert morph.Timeline().changes('Дракон',64000,22400)==[(22400,86)]
assert all(name in panel.MOODS for name,_ in morph.REACTIONS)
beats=[(1600*i,'happy',i) for i in range(1,6)]
assert morph.beats_for(beats,0,9600,panel.MOODS)==[(1,2,1),(3,2,3),(5,2,5)]
assert morph.beats_for(beats,3200,1600,panel.MOODS)==[(0,2,2)]
wire=Wire()
opuswire.send_audio(wire,audio[:6400],'neutral',(86,70,57),(0,[(0,255,3)]))
assert wire.data[4:20]==bytes([213,0,1,0,255,3])+bytes(6)+b'M'+bytes([86,70,57])
