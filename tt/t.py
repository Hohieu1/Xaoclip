import os,time,json,re,unicodedata,glob,numpy as np,soundfile as sf,psutil
from huggingface_hub import HfApi,snapshot_download
os.makedirs('out',exist_ok=True)
i=HfApi().model_info('dogenthq/KorvaTTS',files_metadata=True); print('sha',i.sha)
for f in i.siblings: print(f.rfilename,f.size,(f.lfs.sha256 if f.lfs else ''))
d=snapshot_download('dogenthq/KorvaTTS',revision=i.sha,allow_patterns=['onnx/*','voice_styles/*','*.md']); print(open(d+'/onnx/tts.json').read()[:1500])
import onnx
for f in sorted(glob.glob(d+'/onnx/*.onnx')):
    m=onnx.load(f); print(os.path.basename(f),[(x.name,x.type.tensor_type.elem_type,[q.dim_value or q.dim_param for q in x.type.tensor_type.shape.dim]) for x in m.graph.input],[x.name for x in m.graph.output],'opset',m.opset_import[0].version)
from korvatts import TTS
from faster_whisper import WhisperModel
import jiwer
T=['Kệ hồ cá nhìn hơi luộm thuộm thì che lại bằng tấm này nha cả nhà.','Tấm formex cắt theo kích thước, chỉ cần dán vào là xong, khỏi cần khoan tường.','Bí quyết của mình là chai diệt rêu tảo và viên vi sinh, nước trong veo luôn!','Ai nuôi cá thì nên thử, nhớ đọc kỹ hướng dẫn trước khi dùng nha.','Trời ơi, hút tới đâu sạch tới đó, mê quá đi!','Mua hai tặng một, giá chỉ một trăm chín mươi chín nghìn đồng thôi.']
W=WhisperModel('large-v3-turbo',device='cpu',compute_type='int8')
nz=lambda s:re.sub(r'[^\w\s]',' ',unicodedata.normalize('NFC',s).lower()).split()
def asr(p): return ' '.join(x.text for x in W.transcribe(p,language='vi',beam_size=5)[0])
p=psutil.Process(); r0=p.memory_info().rss
tts=TTS(device='cpu',num_threads=2); print('ram nap',(p.memory_info().rss-r0)//2**20,'MB')
for v in tts.list_voices():
  for st in ([8,16,32] if v in('khanh_vy','quynh_nhu','hoang_nam') else [16]):
    t=time.time(); D=0; e=n=0; bad=[]
    for k,x in enumerate(T):
        w,dd=tts.synthesize(x,v,total_steps=st,seed=1); D+=dd; sf.write(f'out/{v}_{st}_{k}.wav',w,44100)
    t=time.time()-t
    for k,x in enumerate(T):
        h=asr(f'out/{v}_{st}_{k}.wav'); a,b=nz(x),nz(h); q=jiwer.wer(' '.join(a),' '.join(b) or '-'); e+=q*len(a); n+=len(a)
        if q>0: bad.append((round(q,2),h.strip()))
    print('KQ',v,st,'giay may/giay tieng %.2f'%(t/D),'dai %.1f'%D,'sai chu %.1f%%'%(e/n*100),bad[:3],flush=True)
print('ram',(p.memory_info().rss-r0)//2**20)
