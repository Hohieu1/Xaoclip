import os,subprocess
import numpy as np, soxr
from huggingface_hub import hf_hub_download as dl
os.makedirs('m',exist_ok=True); R='pnnbao-ump/VieNeu-TTS-v3-Turbo'; C='OpenMOSS-Team/MOSS-Audio-Tokenizer-Nano-ONNX'; rv='b5daee790bf7f94da74232259b4d8388dd2b80a7'; cv='ceff0d0749bfb3fa2d61149794ec6feef0d1e1ae'
for f in ['vieneu_prefill.onnx','vieneu_decode_step.onnx','vieneu_acoustic_cached.onnx','vieneu_backbone_shared.data','vieneu_v3_heads.npz','tokenizer.json']: os.link(os.path.realpath(dl(R,'onnx_int8/'+f,revision=rv)),'m/'+f)
for f in ['denoiser.onnx','speaker_encoder.onnx']: os.link(os.path.realpath(dl(R,f,revision=rv)),'m/'+f)
for f in ['moss_audio_tokenizer_decode_step.onnx','moss_audio_tokenizer_decode_shared.data','moss_audio_tokenizer_encode.onnx','moss_audio_tokenizer_encode.data']: os.link(os.path.realpath(dl(C,f,revision=cv)),'m/'+f)
os.link('sg/python/sea_g2p/sea_g2p.bin','m/sea_g2p.bin')
from vieneu import Vieneu
v=Vieneu(precision='int8',threads=2); e=v.engine; np.random.seed(3)
cos=lambda a,b: float(np.dot(a,b)/np.linalg.norm(a)/np.linalg.norm(b))
def doc(f): L=open(f).read().split('\n'); return np.array(L[0].split(),np.float32),np.array(L[2].split(),int).reshape(-1,16)
def chay(a): r=subprocess.run(a,capture_output=True,text=True); print(r.stdout[-900:].strip(),r.stderr[-3000:]); return r.returncode
T='Chào cả nhà, hôm nay mình kể cho mọi người nghe chuyện chăm cái hồ cá nhỏ ở nhà. Sáng nào ngủ dậy mình cũng ra ngắm một lúc, thấy đàn cá bơi qua bơi lại là tự nhiên hết mệt. Có hôm nước hơi đục, mình phải ngồi hút cặn cả buổi.'
X={}
for n in ['Trúc Ly','Hải Đăng','Ngọc Trân','Quang Sơn']:
    w=np.asarray(v.infer(T,voice=n),np.float32); on=w+0.012*np.random.normal(size=len(w)).astype(np.float32); X[n]=w
    for ten,y in [('sach',w),('on',on)]:
        s=y[:int(7.3*48000)]; s.astype(np.float32).tofile('mau.f32'); ok=chay(['./chay','m','mau.f32','48000','0','1','g.txt']); 
        if ok: continue
        se,co=doc('g.txt'); pe,pc=e.prepare_reference(s,sr=48000); k=min(len(co),len(pc)); print('SO',n,ten,'dau giong cos',round(cos(se,pe),5),'ma tieng',len(co),len(pc),'trung % tung lop',[int(100*(co[:k,q]==pc[:k,q]).mean()) for q in range(4)])
    y=np.concatenate([np.zeros(40000),on]).astype(np.float32); y.tofile('mau.f32'); chay(['./chay','m','mau.f32','48000','1','1','g.txt'])
    open('viec.txt','w').write('say\tMình mới thử gói vi sinh này, hai tháng nay nước lúc nào cũng trong veo, mà cá lại bơi khoẻ hơn hẳn!\tra.f32\n'); chay(['./chay','m','g.txt','viec.txt']); r=np.fromfile('ra.f32',np.float32); X['lay_'+n]=r; X['ma_'+n]=None
enc=e._ensure_speaker_encoder(); V={n:enc.embed(x,48000) for n,x in X.items() if x is not None}
for n in ['Trúc Ly','Hải Đăng','Ngọc Trân','Quang Sơn']: print('GIONG lay tu',n,{m:round(cos(V['lay_'+n],V[m]),2) for m in V if not m.startswith('lay_')})
on.astype(np.float32).tofile('mau.f32'); print('ASAN',chay(['./chayasan','m','mau.f32','48000','1','1','g2.txt']))
y=soxr.resample(on,48000,44100).astype(np.float32); y.tofile('mau.f32'); chay(['./chay','m','mau.f32','44100','1','1','g3.txt']); np.zeros(480000,np.float32).tofile('mau.f32'); print('im lang ma',chay(['./chay','m','mau.f32','48000','1','1','g4.txt']))
