import onnxruntime; print('ORT',onnxruntime.__version__)
import json,os,subprocess,random,re
import numpy as np
from huggingface_hub import hf_hub_download as dl
os.makedirs('m',exist_ok=True); R='pnnbao-ump/VieNeu-TTS-v3-Turbo'; C='OpenMOSS-Team/MOSS-Audio-Tokenizer-Nano-ONNX'
for f in ['vieneu_prefill.onnx','vieneu_decode_step.onnx','vieneu_acoustic_cached.onnx','vieneu_backbone_shared.data','vieneu_v3_heads.npz','tokenizer.json']: os.link(os.path.realpath(dl(R,'onnx_int8/'+f,revision='b5daee790bf7f94da74232259b4d8388dd2b80a7')),'m/'+f)
for f in ['moss_audio_tokenizer_decode_step.onnx','moss_audio_tokenizer_decode_shared.data']: os.link(os.path.realpath(dl(C,f,revision='ceff0d0749bfb3fa2d61149794ec6feef0d1e1ae')),'m/'+f)
os.link('sg/python/sea_g2p/sea_g2p.bin','m/sea_g2p.bin'); print('TONG MB',sum(os.path.getsize('m/'+f) for f in os.listdir('m'))/1e6); os.system('sha256sum m/tokenizer.json; stat -c "%n %s" m/*')
from vieneu import Vieneu
from vieneu_utils.phonemize_text import phonemize_text_with_emotions as ph
v=Vieneu(precision='int8',threads=2); e=v.engine; e.babble_retries=0
print('EPS',e.xvec_ln_eps)
def giong(n):
    p=v.get_preset_voice(n); c=np.asarray(p['codes']); open(f'v_{n}.txt','w').write(' '.join(map(repr,map(float,p['speaker_emb'])))+f'\n{len(c)}\n'+' '.join(map(str,c.reshape(-1)))); return p,f'v_{n}.txt'
T=['Nhiều anh em nuôi cá cứ thắc mắc tại sao nước hồ lọc mãi vẫn đục ngầu.','Mình mới thử gói vi sinh này, hai tháng nay nước lúc nào cũng trong veo, mà cá lại bơi khoẻ hơn hẳn!','Hồ 60cm chỉ cần thả 5 viên, giá có 120k thôi, anh em bấm vào giỏ hàng góc trái xem thử nha.','Được luôn!','Xem ngay.','Có 3 loại: S, M và L — "mặc cực kỳ mát", không bí… bạn tin không?','Mua 2 tặng 1, ship COD toàn quốc, check hàng thoải mái','Pin 5000mAh sạc nhanh 33W, màn AMOLED 120Hz.','Combo skincare này review trên TikTok quá trời luôn á.','Giảm 50% còn 99.000đ đến 23:59 ngày 31/12/2026!']
W=re.sub(r'[^\w\s]','',' '.join(T)).split(); random.seed(1); P=[ph(t) for t in T]+[ph(' '.join(random.choices(W,k=random.randint(1,30)))+random.choice(['.','!','?',', ừ','...'])) for _ in range(300)]+[a+b+c for a,b,c in [("it's ",'"x"  y',"  "),('a\n b','\n\n','c 1 2'),('(ˈaː6)','  ,.?','…')]]
def viec(L,giongf,exe='./chay'):
    open('viec.txt','w').write('\n'.join(L)+'\n'); r=subprocess.run(exe.split()+['m',giongf,'viec.txt'],capture_output=True,text=True); print(r.stdout[-1500:],r.stderr[-3000:]); return r.stdout
p,f=giong('Trúc Ly'); P=[x for x in P if '\n' not in x and '\t' not in x]
viec([f'ids\t{x}\tid{i}' for i,x in enumerate(P)],f)
sai=[(x,e.tokenizer.encode(x,add_special_tokens=False).ids,list(map(int,open(f'id{i}').read().split()))) for i,x in enumerate(P)]; sai=[s for s in sai if s[1]!=s[2]]; print('IDS',len(P),'SAI',len(sai),sai[:3])
for n in ['Trúc Ly','Hải Đăng']:
    p,f=giong(n); od=e._decode_codes; G=[]
    def dc(c): G.append(np.asarray(c)); return od(c)
    e._decode_codes=dc
    for t in T: e.infer(phonemes=ph(t),speaker_emb=p['speaker_emb'],ref_codes=p['codes'],temperature=0)
    e._decode_codes=od; viec([f'c\t{ph(t)}\tc{i}' for i,t in enumerate(T)],f)
    for i,g in enumerate(G): c=np.array(open(f'c{i}').read().split(),int).reshape(-1,16); k=min(len(c),len(g)); d=(c[:k]!=g[:k]).any(1); print('MA',n,i,'dai',len(g),len(c),'lech tu khung',int(d.argmax()) if d.any() else None)


p,f=giong('Trúc Ly'); os.environ['VD']='dump'; x=ph(T[1]); viec([f'c\t{x}\tcc'],f); a=np.fromfile('dump',np.float32).reshape(-1,768)
rows=e._build_rows(x,p['codes'],16); em=e._embed_rows(rows,e._speaker_anchor(p['speaker_emb'])); print('NHUNG',em.shape,a.shape,abs(em[0]-a[:-1]).max(),abs(em).max())
def pre(z): return e.sess_pre.run(None,{'inputs_embeds':z.astype(np.float32)})[0][0,-1]
h=pre(em); h1=pre(a[None,:-1]); h2=pre(em+np.random.default_rng(0).normal(0,1e-6,em.shape)); h3=pre(em); print('AN  python-chay lai',abs(h-h3).max(),'python nhung cua C++',abs(h-h1).max(),'nhieu 1e-6',abs(h-h2).max(),'C++',abs(h-a[-1]).max(),'co lon',abs(h).max(),np.dot(h,a[-1])/np.linalg.norm(h)/np.linalg.norm(a[-1]))
cc=np.array(open('cc').read().split(),int).reshape(-1,16)
oe=e._embed_rows; G=[]; od=e._decode_codes
e._decode_codes=lambda c:(G.append(np.asarray(c)),od(c))[1]
for k in range(4):
    r=np.random.default_rng(k); e._embed_rows=(lambda *q,r=r:(oe(*q)+(r.normal(0,1e-6,1) if k else 0)).astype(np.float32)); e.infer(phonemes=x,speaker_emb=p['speaker_emb'],ref_codes=p['codes'],temperature=0)
def lech(a,b): n=min(len(a),len(b)); q=np.argwhere(a[:n]!=b[:n]); return tuple(map(int,q[0])) if len(q) else None
print('LECH khung,lop: python voi python+nhieu 1e-6',[lech(G[0],g) for g in G[1:]],'python voi C++',lech(G[0],cc),'khung 0',G[0][0].tolist(),cc[0].tolist())
