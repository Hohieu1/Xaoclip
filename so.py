import os,subprocess
import numpy as np, soxr
from huggingface_hub import hf_hub_download as dl
os.makedirs('m',exist_ok=True); R='pnnbao-ump/VieNeu-TTS-v3-Turbo'; C='OpenMOSS-Team/MOSS-Audio-Tokenizer-Nano-ONNX'; rv='b5daee790bf7f94da74232259b4d8388dd2b80a7'; cv='ceff0d0749bfb3fa2d61149794ec6feef0d1e1ae'
for f in ['vieneu_prefill.onnx','vieneu_decode_step.onnx','vieneu_acoustic_cached.onnx','vieneu_backbone_shared.data','vieneu_v3_heads.npz','tokenizer.json']: os.link(os.path.realpath(dl(R,'onnx_int8/'+f,revision=rv)),'m/'+f)
for f in ['denoiser.onnx','speaker_encoder.onnx']: os.link(os.path.realpath(dl(R,f,revision=rv)),'m/'+f)
for f in ['moss_audio_tokenizer_decode_step.onnx','moss_audio_tokenizer_decode_shared.data','moss_audio_tokenizer_encode.onnx','moss_audio_tokenizer_encode.data']: os.link(os.path.realpath(dl(C,f,revision=cv)),'m/'+f)
os.link('sg/python/sea_g2p/sea_g2p.bin','m/sea_g2p.bin')


v={}; from vieneu import Vieneu
V=Vieneu(precision='int8',threads=2); p=V.get_preset_voice('Trúc Ly'); c=np.tile(np.asarray(p['codes']),(4,1))[:100]; del V
open('g100.txt','w').write(' '.join(map(repr,map(float,p['speaker_emb'])))+f'\n{len(c)}\n'+' '.join(map(str,c.reshape(-1))))
T=['Trời ơi cái hồ nhà mình hôm qua đục ngầu luôn.','Hoá ra là tại mình lắp máy lọc quá yếu.','Con này nhỏ xíu mà hút khoẻ lắm nha.','Vừa lọc nước, vừa thổi oxy cho cá luôn.','Gắn giác hút lên thành kính là dính chắc.','Chạy cả đêm mà êm ru, không nghe gì hết.','Sáng ra nhìn nước trong veo, cá bơi khoẻ hẳn.','Ai nuôi cá mà lười thay nước thì xem thử nha.']
open('cau.txt','w').write('\n'.join(T)+'\n'); open('cau2.txt','w').write('\n'.join(T[:2])+'\n'); open('viec.txt','w').write('\n'.join(f'say\t{t}\tw{i}' for i,t in enumerate(T))+'\n')
def chay(*a): r=subprocess.run(a,capture_output=True,text=True); print(r.stdout.strip()[-900:],r.stderr[-1500:],flush=True)
K=['taskset','-c','0,1']
for l in range(2):
    print('CU'); chay(*K,'./toccu','m','g100.txt','cau.txt','2','1'); print('MOI chua co tep phu'); chay(*K,'./toc','m','g100.txt','cau.txt','1','2')
chay('./chay','m','g100.txt','viec.txt'); A=[np.fromfile(f'w{i}',np.float32) for i in range(8)]
os.link(os.path.realpath(dl(C,'moss_audio_tokenizer_decode_full.onnx',revision=cv)),'m/moss_audio_tokenizer_decode_full.onnx')
for l in range(2): print('MOI co tep phu'); chay(*K,'./toc','m','g100.txt','cau.txt','1','2')
chay('./chay','m','g100.txt','viec.txt'); B=[np.fromfile(f'w{i}',np.float32) for i in range(8)]; print('KHAC SONG AM',[(len(a)==len(b)) and round(float(abs(a-b).max()),6) for a,b in zip(A,B)])
print('TSAN'); r=subprocess.run(['./toctsan','m','g100.txt','cau2.txt','1','2'],capture_output=True,text=True); W=r.stderr.split('WARNING'); print(r.stdout[-300:],'canh bao',len(W)-1,[w[:900] for w in W[1:]][:2])
