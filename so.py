import os,subprocess
import numpy as np, soxr
from huggingface_hub import hf_hub_download as dl
os.makedirs('m',exist_ok=True); R='pnnbao-ump/VieNeu-TTS-v3-Turbo'; C='OpenMOSS-Team/MOSS-Audio-Tokenizer-Nano-ONNX'; rv='b5daee790bf7f94da74232259b4d8388dd2b80a7'; cv='ceff0d0749bfb3fa2d61149794ec6feef0d1e1ae'
for f in ['vieneu_prefill.onnx','vieneu_decode_step.onnx','vieneu_acoustic_cached.onnx','vieneu_backbone_shared.data','vieneu_v3_heads.npz','tokenizer.json']: os.link(os.path.realpath(dl(R,'onnx_int8/'+f,revision=rv)),'m/'+f)
for f in ['denoiser.onnx','speaker_encoder.onnx']: os.link(os.path.realpath(dl(R,f,revision=rv)),'m/'+f)
for f in ['moss_audio_tokenizer_decode_step.onnx','moss_audio_tokenizer_decode_shared.data','moss_audio_tokenizer_encode.onnx','moss_audio_tokenizer_encode.data']: os.link(os.path.realpath(dl(C,f,revision=cv)),'m/'+f)
os.link('sg/python/sea_g2p/sea_g2p.bin','m/sea_g2p.bin')


from vieneu import Vieneu
from vieneu_utils.phonemize_text import phonemize_text_with_emotions as ph
v=Vieneu(precision='int8',threads=2); p=v.get_preset_voice('Trúc Ly'); c=np.asarray(p['codes']); c=np.tile(c,(4,1))[:100]
open('g100.txt','w').write(' '.join(map(repr,map(float,p['speaker_emb'])))+f'\n{len(c)}\n'+' '.join(map(str,c.reshape(-1)))); open('g50.txt','w').write(' '.join(map(repr,map(float,p['speaker_emb'])))+f'\n50\n'+' '.join(map(str,c[:50].reshape(-1)))); del v
T=['Trời ơi cái hồ nhà mình hôm qua đục ngầu luôn.','Hoá ra là tại mình lắp máy lọc quá yếu.','Con này nhỏ xíu mà hút khoẻ lắm nha.','Vừa lọc nước, vừa thổi oxy cho cá luôn.','Gắn giác hút lên thành kính là dính chắc.','Chạy cả đêm mà êm ru, không nghe gì hết.','Sáng ra nhìn nước trong veo, cá bơi khoẻ hẳn.','Ai nuôi cá mà lười thay nước thì xem thử nha.']
open('cau.txt','w').write('\n'.join(T)+'\n'); open('cau2.txt','w').write('\n'.join(T[:2])+'\n')
def chay(*a): r=subprocess.run(a,capture_output=True,text=True); print(r.stdout.strip(),r.stderr[-1500:],flush=True)
os.system('nproc; lscpu | grep Model.name'); C=['taskset','-c','0,1']
print('CU'); chay(*C,'./toccu','m','g100.txt','cau.txt','2','1')
for g in ['g100.txt','g50.txt']:
    for th,ss in [('2','1'),('1','1'),('1','2')]: chay(*C,'./toc','m',g,'cau.txt',th,ss)
chay('./toc','m','g100.txt','cau.txt','1','3'); chay('./toc','m','g100.txt','cau.txt','2','2')
x=ph(T[0]); open('viec.txt','w').write(f'c\t{x}\tc1\nc\t{x}\tc2\n'); chay('./chay','m','g50.txt','viec.txt'); print('hai lan giong nhau',open('c1').read()==open('c2').read())
print('TSAN'); r=subprocess.run(['./toctsan','m','g50.txt','cau2.txt','1','2'],capture_output=True,text=True); print(r.stdout[-300:]); W=r.stderr.split('WARNING'); print(len(W)-1,[w[:700] for w in W[1:] if 'VieNeu.cpp' in w][:3])
