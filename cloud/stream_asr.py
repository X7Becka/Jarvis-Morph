"""Single-shot recognizers and an isolated reusable GigaAM worker."""
import json,signal,sys,time,struct
signal.alarm(28)

def vosk_stream():
    import vosk
    vosk.SetLogLevel(-1)
    rec=vosk.KaldiRecognizer(vosk.Model('vosk-model-small-ru-0.22'),16000)
    parts=[]
    while data:=sys.stdin.buffer.read1(3200):
        if rec.AcceptWaveform(data):parts.append(json.loads(rec.Result())['text'])
    parts.append(json.loads(rec.FinalResult())['text'])
    return ' '.join(filter(None,parts))

def load(engine):
    sys.path.insert(0,'asr-v1/lib')
    import sherpa_onnx as sh,numpy as np
    if engine=='tiny':
        d='asr-v1/tiny/tiny-'
        rec=sh.OfflineRecognizer.from_whisper(encoder=d+'encoder.int8.onnx',
            decoder=d+'decoder.int8.onnx',tokens=d+'tokens.txt',language='ru')
    elif engine=='giga':
        d='asr-v1/giga/'
        rec=sh.OfflineRecognizer.from_transducer(encoder=d+'encoder.int8.onnx',
            decoder=d+'decoder.onnx',joiner=d+'joiner.onnx',tokens=d+'tokens.txt',
            feature_dim=64,model_type='nemo_transducer')
    else:raise ValueError('Unknown ASR engine')
    return rec

def decode(rec,data):
    import numpy as np
    samples=np.frombuffer(data,dtype='<i2').astype('float32')/32768
    if not samples.any():return ''
    s=rec.create_stream()
    s.accept_waveform(16000,samples)
    rec.decode_stream(s)
    return s.result.text.strip()

def worker():
    start=time.monotonic()
    rec=load('giga')
    def send(**fields):
        print(json.dumps(fields),flush=True)
    signal.alarm(0)
    send(load=round((time.monotonic()-start)*1000))
    while header:=sys.stdin.buffer.read(4):
        signal.alarm(15)
        size=struct.unpack('!I',header)[0]
        if not 0<size<=501*640 or size%2:raise ValueError('bad audio size')
        data=sys.stdin.buffer.read(size)
        if len(data)!=size:return
        start=time.monotonic()
        text=decode(rec,data)
        send(text=text,decode=round((time.monotonic()-start)*1000))
        del data,text
        signal.alarm(0)

if __name__=='__main__':
    engine=sys.argv[1] if len(sys.argv)>1 else 'vosk'
    if engine=='worker':worker()
    else:sys.stdout.write(vosk_stream() if engine=='vosk' else decode(load(engine),sys.stdin.buffer.read()))
