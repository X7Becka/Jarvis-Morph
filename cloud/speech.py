"""One process per stage so recognition, synthesis and RVC never compete for RAM."""
import sys,json,time,resource
def recognize(data):
    import vosk
    vosk.SetLogLevel(-1)
    rec=vosk.KaldiRecognizer(vosk.Model('vosk-model-small-ru-0.22'),16000)
    rec.AcceptWaveform(data)
    return json.loads(rec.FinalResult())['text'].encode()

def speak(data):
    from piper_tts import PiperVoice
    import audioop
    v=PiperVoice.load('ruslan.onnx')
    raw=b''.join(c.audio_int16_bytes for c in v.synthesize(data.decode()))
    return audioop.ratecv(raw,2,1,v.config.sample_rate,16000,None)[0]

def convert(data):
    import numpy as np,onnxruntime as ort,parselmouth,audioop
    x=np.frombuffer(data,'<i2').astype('f')/32768
    active=np.flatnonzero(abs(x)>.003)
    x=x[max(0,active[0]-1280):active[-1]+2400]
    pad=3200
    signal=np.pad(x,(pad,pad+(-len(x))%320+320))
    pitch=parselmouth.Sound(signal,16000).to_pitch_ac(time_step=.01,voicing_threshold=.6,pitch_floor=60,pitch_ceiling=350)
    opts=ort.SessionOptions()
    opts.intra_op_num_threads=1
    opts.inter_op_num_threads=1
    opts.enable_cpu_mem_arena=False
    opts.enable_mem_pattern=False
    enc=ort.InferenceSession('enc8.model',opts)
    features=enc.run(None,{'x':signal[None]})[0].repeat(2,axis=1)
    del enc
    n=features.shape[1]
    f0=np.interp(np.arange(n)*.01,pitch.xs(),pitch.selected_array['frequency'],left=0,right=0).astype('f')
    mel=lambda hz:1127*np.log1p(hz/700)
    bins=np.clip(np.rint(1+254*(mel(f0)-mel(50))/(mel(1100)-mel(50))),1,255).astype('int64')
    dec=ort.InferenceSession('decoder.model',opts)
    chunks=[]
    for i in range(0,n,160):
        a,b=max(0,i-20),min(n,i+180)
        inp={'features':features[:,a:b],'bins':bins[None,a:b],'pitch':f0[None,a:b]}
        raw=dec.run(None,inp)[0][0,0]
        chunks.append(raw[(i-a)*400:(i-a+160)*400].copy())
    out=np.concatenate(chunks)
    peak=np.max(np.abs(out))
    if not np.isfinite(peak) or peak<.001: raise ValueError('bad voice')
    pcm=(out*(.88*32767/peak)).astype('<i2').tobytes()
    return audioop.ratecv(pcm,2,1,40000,16000,None,1,1)[0][pad*2:2*(pad+len(x))]
if __name__=='__main__':
    t=time.monotonic()
    action=sys.argv[1]
    data={'asr':recognize,'tts':speak,'maxim':convert}[action](sys.stdin.buffer.read())
    print(action,len(data),round(time.monotonic()-t,2),resource.getrusage(0).ru_maxrss,file=sys.stderr)
    sys.stdout.buffer.write(data)
