import typed
from unittest.mock import patch

def rejects(err,text):
    try:typed.submit(text)
    except err:return
    raise AssertionError('accepted invalid submit')

with patch('typed.time.monotonic') as clock:
    clock.return_value=1
    rejects(typed.Offline,'test')
    assert typed.heartbeat()==bytes([0])
    for text in ['  ','x'*2001,None,'\0']:rejects(ValueError,text)
    key=typed.submit(' привет\nкубик ')['id']
    rejects(typed.Busy,'twice')
    assert typed.heartbeat()==bytes([1])
    assert typed.take()=='привет\nкубик' and typed.take() is None
    rejects(typed.Busy,'twice')
    typed.finish(True,'ответ')
    assert typed.status(key)['reply']=='ответ'
    assert 'reply' not in typed.status('another tab')
    key=typed.submit('не читать')["id"]
    clock.return_value=14
    assert typed.take() is None and typed.status(key)['stage']=='expired'
    rejects(typed.Offline,'late')
    clock.return_value=80
    assert not typed.status(key)['online'] and not typed.job
print('Typed checks OK')
