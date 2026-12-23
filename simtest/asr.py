import glob,base64,wave
from faster_whisper import WhisperModel
W=WhisperModel('large-v3-turbo',device='cpu',compute_type='int8')
for f in sorted(glob.glob('out/simwav*.json')):
    w=wave.open('a.wav','wb'); w.setnchannels(1); w.setsampwidth(2); w.setframerate(48000); w.writeframes(base64.b64decode(open(f).read())); w.close()
    print('NGHE',f[10:-5],'|',' '.join(x.text for x in W.transcribe('a.wav',language='vi',beam_size=5)[0]).strip(),flush=True)
