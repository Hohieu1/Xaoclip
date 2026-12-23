import glob,json,base64,re,unicodedata,wave
from faster_whisper import WhisperModel
W=WhisperModel('large-v3-turbo',device='cpu',compute_type='int8')
for f in sorted(glob.glob('out/simwav_*.json')):
    s=open(f).read()
    try: s=json.loads(s) if s[:1]=='"' else s
    except Exception: pass
    n=f[4:-5]+'.wav'; w=wave.open(n,'wb'); w.setnchannels(1); w.setsampwidth(2); w.setframerate(SR:=48000 if False else int(open('out/sr').read())); w.writeframes(base64.b64decode(s)); w.close()
    print('NGHE',n,'|',' '.join(x.text for x in W.transcribe(n,language='vi',beam_size=5)[0]).strip(),flush=True)
