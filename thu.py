import json,time,os,sys,hashlib,platform,glob
import numpy as np, soundfile as sf
from huggingface_hub import HfApi
print(platform.machine(),os.cpu_count())
for r in ['pnnbao-ump/VieNeu-TTS-v3-Turbo','OpenMOSS-Team/MOSS-Audio-Tokenizer-Nano-ONNX','pnnbao-ump/VieNeu-TTS-v3-Nano']:
    i=HfApi().model_info(r,files_metadata=True); print('REPO',r,i.sha,(i.card_data or {}).get('license') if i.card_data else None)
    for s in i.siblings: print('  ',s.rfilename,s.size,s.lfs.sha256 if s.lfs else '')
T=['Nhiều anh em nuôi cá cứ thắc mắc tại sao nước hồ lọc mãi vẫn đục ngầu.',
'Mình mới thử gói vi sinh này, hai tháng nay nước lúc nào cũng trong veo, mà cá lại bơi khoẻ hơn hẳn!',
'Hồ 60cm chỉ cần thả 5 viên, giá có 120k thôi, anh em bấm vào giỏ hàng góc trái xem thử nha.']
from vieneu import Vieneu
from vieneu_utils.phonemize_text import phonemize_text_with_emotions as ph
J={'ph':[(t,ph(t)) for t in T]}
import resource
def run(tag,**k):
    t0=time.time(); v=Vieneu(**k); print('LOAD',tag,round(time.time()-t0,1))
    return v
def io(s): return {'in':[(a.name,a.type,a.shape) for a in s.get_inputs()],'out':[(a.name,a.type,a.shape) for a in s.get_outputs()]}
for tag,k,vs in [('int8',dict(precision='int8'),['Trúc Ly','Ngọc Huyền','Mai Anh','Hải Đăng']),('fp32',dict(),['Trúc Ly','Ngọc Huyền']),('nano',dict(mode='v3nano'),['Trúc Ly'])]:
    try:
        v=run(tag,**k); e=v.engine
        if tag!='nano':
            for th in (0,):
                print('THREADS',e.ort_intra_op_threads)
            for n in ('sess_pre','sess_dec','sess_ac','sess_codec_step','sess_codec_dec'): print('IO',n,json.dumps(io(getattr(e,n)))[:1800] if tag=='int8' else '')
            if tag=='int8':
                print('CFG',json.dumps(e.cfg)); tk=json.loads(e.tokenizer.to_str()); m=tk['model']
                print('TOK',{a:(b if a!='model' else None) for a,b in tk.items() if a!='added_tokens'}); print('TOKM',{a:(b if not isinstance(b,(dict,list)) else (type(b).__name__,len(b),str(b)[:600])) for a,b in m.items()}); print('ADDED',str(tk['added_tokens'])[:1500])
                for a in ('text_emb','audio_emb','xvec_w'): print('NPZ',a,getattr(e,a).shape)
                print('SPEC',json.dumps(e._codec_stream_spec)[:3500])
                J['ids']=[e.tokenizer.encode(p,add_special_tokens=False).ids for _,p in J['ph']]
            # tham chiếu không ngẫu nhiên
            pv=v.get_preset_voice('Trúc Ly'); cap={}
            od=e._decode_codes
            def dc(c): cap['c']=np.asarray(c); return od(c)
            e._decode_codes=dc; e.babble_retries=0
            w=e.infer(phonemes=J['ph'][0][1],speaker_emb=np.asarray(pv['speaker_emb']),ref_codes=np.asarray(pv['codes']),temperature=0)
            e._decode_codes=od; J['greedy_'+tag]=cap['c'].tolist(); sf.write(f'ra/{tag}_greedy.wav',w,48000)
        for n in vs:
            for i,t in enumerate(T):
                t0=time.time(); w=v.infer(t,voice=n); d=time.time()-t0; sr=v.sample_rate
                print('RUN',tag,n,i,'giay',round(len(w)/sr,2),'mat',round(d,2),'RTF',round(d/(len(w)/sr),2),'rssMB',resource.getrusage(resource.RUSAGE_SELF).ru_maxrss//1048576,flush=True); sf.write(f'ra/{tag}_{n}_{i}.wav',w,sr)
        del v,e
    except Exception as x:
        import traceback; traceback.print_exc()
json.dump(J,open('ra/ref.json','w'),ensure_ascii=False)
