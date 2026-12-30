import os,subprocess
import numpy as np, soxr
from huggingface_hub import hf_hub_download as dl
os.makedirs('m',exist_ok=True); R='pnnbao-ump/VieNeu-TTS-v3-Turbo'; C='OpenMOSS-Team/MOSS-Audio-Tokenizer-Nano-ONNX'; rv='b5daee790bf7f94da74232259b4d8388dd2b80a7'; cv='ceff0d0749bfb3fa2d61149794ec6feef0d1e1ae'
for f in ['vieneu_prefill.onnx','vieneu_decode_step.onnx','vieneu_acoustic_cached.onnx','vieneu_backbone_shared.data','vieneu_v3_heads.npz','tokenizer.json']: os.link(os.path.realpath(dl(R,'onnx_int8/'+f,revision=rv)),'m/'+f)
for f in ['denoiser.onnx','speaker_encoder.onnx']: os.link(os.path.realpath(dl(R,f,revision=rv)),'m/'+f)
for f in ['moss_audio_tokenizer_decode_step.onnx','moss_audio_tokenizer_decode_shared.data','moss_audio_tokenizer_encode.onnx','moss_audio_tokenizer_encode.data']: os.link(os.path.realpath(dl(C,f,revision=cv)),'m/'+f)
os.link('sg/python/sea_g2p/sea_g2p.bin','m/sea_g2p.bin')


C2='''
import onnxruntime as o,numpy as np,time,sys,os
os.sched_setaffinity(0,{0,1}); k,F,cw,th=sys.argv[1],int(sys.argv[2]),int(sys.argv[3]),int(sys.argv[4]); so=o.SessionOptions(); so.intra_op_num_threads=th; so.enable_cpu_mem_arena=False; so.enable_mem_pattern=False
s=o.InferenceSession('m/moss_audio_tokenizer_decode_%s.onnx'%k,so); c=np.random.default_rng(0).integers(0,1024,(1,F,16),dtype=np.int32); mem=lambda:[l.split()[1] for l in open('/proc/self/status') if l.startswith('VmHWM')][0]; m0=int(mem())
def chay():
    if k=='full': return s.run(['audio'],{'audio_codes':c,'audio_code_lengths':np.array([F],np.int32)})[0]
    st={i.name:np.full(i.shape,-1 if 'positions' in i.name else 0,np.int32 if 'int32' in i.type else np.float32) for i in s.get_inputs() if not i.name.startswith('audio_code')}; R=[]; N=[x.name for x in s.get_outputs()]
    for a in range(0,F,cw):
        q=c[:,a:a+cw]; r=dict(zip(N,s.run(None,{'audio_codes':q,'audio_code_lengths':np.array([q.shape[1]],np.int32),**st}))); R.append(r['audio']); st={n:r[n.replace('_positions_','_positions_out_') if 0 else [z for z in N if z.replace('_out_','_')==n][0]] for n in st}
    return np.concatenate(R,-1)
chay(); t=time.time(); [chay() for _ in range(4)]; w=chay(); print(k,'khung',F,'cum',cw,'luong',th,'ms moi khung %.1f'%((time.time()-t)/5/F*1000),'MB them',(int(mem())-m0)//1024, 'tong',float(abs(w).sum()))
'''
open('cd.py','w').write(C2); os.link(os.path.realpath(dl(C,'moss_audio_tokenizer_decode_full.onnx',revision=cv)),'m/moss_audio_tokenizer_decode_full.onnx')
for F in (13,26,60,120):
    for k,cw,th in [('step',8,1),('step',16,1),('step',25,1),('full',0,1),('full',0,2)]: r=subprocess.run(['python','cd.py',k,str(F),str(cw),str(th)],capture_output=True,text=True); print(r.stdout.strip(),r.stderr[-500:],flush=True)
