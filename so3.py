import ctypes as C, numpy as np, sys, os, time
L=C.CDLL(os.path.abspath(sys.argv[1])); F=lambda a:a.ctypes.data_as(C.POINTER(C.c_float)); I=lambda a:a.ctypes.data_as(C.POINTER(C.c_int32))
L.vn_open.restype=C.c_void_p; L.t_vi.restype=C.c_char_p; L.t_song.restype=C.c_int64; L.t_songcu.restype=C.c_int64
for f in ('t_ph','t_emb','t_than','t_am','t_song','t_songcu','t_vi','vn_codes','vn_close'): getattr(L,f).argtypes=None
e=C.create_string_buffer(400); t=time.time(); a=L.vn_open(b'm',2,e,400); print('MO loi moi %.2fs'%(time.time()-t), e.value, 'vi:',L.t_vi(C.c_void_p(a))); t=time.time(); b=L.vn_open(b'm',0,e,400); print('MO cu %.2fs'%(time.time()-t),e.value)
a=C.c_void_p(a); b=C.c_void_p(b)
v=open('g100.txt').read().split(); spk=np.array(v[:192],np.float32); n=int(v[192]); cd=np.array(v[193:],np.int32).copy()
T=[x for x in open('cau.txt').read().split('\n') if x]; P=[]
for x in T: o=C.create_string_buffer(4000); L.t_ph(a,x.encode(),o,4000); P.append(o.value)
fp=len(sys.argv)>2
if fp:
    import onnxruntime as ort
    so=ort.SessionOptions(); S=lambda d,f: ort.InferenceSession(f'{d}/{f}',so,providers=['CPUExecutionProvider'])
    q=S('m','vieneu_prefill.onnx'); r=S('fp','vieneu_prefill.onnx'); aq=S('m','vieneu_acoustic_cached.onnx'); ar=S('fp','vieneu_acoustic_cached.onnx'); z=np.load('m/vieneu_v3_heads.npz'); te=z['text_emb']; ae=z['audio_emb']
    rel=lambda x,y: float(np.sqrt(((x-y)**2).mean()/(y**2).mean()))
    def am(s,h,c):
        o=s.run(None,{'token_emb':np.stack([h,te[5]])[None].astype(np.float32),'position_ids':np.array([[0,1]]),'past_k_0':np.zeros((1,8,0,96),np.float32),'past_v_0':np.zeros((1,8,0,96),np.float32)}); R=[o[0][0,0],o[0][0,1]]
        for k in range(1,16): o=s.run(None,{'token_emb':ae[k-1][c[k-1]].reshape(1,1,768).astype(np.float32),'position_ids':np.array([[k+1]]),'past_k_0':o[1],'past_v_0':o[2]}); R.append(o[0][0,0])
        return np.stack(R)
    for p in P[:4]:
        x=np.zeros((700,768),np.float32); m=L.t_emb(a,p,F(spk),I(cd),n,F(x)); x=x[:m].copy(); o=np.zeros((m,768),np.float32); L.t_than(a,F(x),m,F(o)); hq=q.run(None,{'inputs_embeds':x[None]})[0][0]; hr=r.run(None,{'inputs_embeds':x[None]})[0][0]
        c=cd[:16].copy(); oa=np.zeros((17,768),np.float32); h=hr[-1].copy(); L.t_am(a,F(h),I(c),F(oa)); A1=am(aq,h,c); A2=am(ar,h,c)
        top=lambda H: [int((ae[k]@H[k+1]).argmax()) for k in range(16)]
        print('T',m,'THAN so voi mau goc 32 bit: moi',round(rel(o,hr),4),'cu',round(rel(hq,hr),4),'| hang cuoi moi',round(rel(o[-1],hr[-1]),4),'cu',round(rel(hq[-1],hr[-1]),4),'| AM moi',round(rel(oa,A2),4),'cu',round(rel(A1,A2),4),'| ma trung moi',sum(i==j for i,j in zip(top(oa),top(A2))),'cu',sum(i==j for i,j in zip(top(A1),top(A2))))
for nf in (5,23,50,77,130,300):
    c=np.concatenate([cd]*4)[:nf*16].copy(); w=np.zeros(nf*3840+10,np.float32); u=w.copy(); t=time.time(); k=L.t_song(a,I(c),nf,F(w)); t1=time.time(); j=L.t_songcu(b,I(c),nf,F(u)); t2=time.time(); print('SONG',nf,'khung',k,j,'lech',float(np.abs(w[:k]-u[:k]).max()),'to nhat',float(np.abs(u).max()),'moi %.0f ms cu %.0f ms'%((t1-t)*1e3,(t2-t1)*1e3))
def codes(h,p): o=np.zeros(8000,np.int32); k=L.vn_codes(h,p,F(spk),I(cd),n,I(o),8000); return o[:k].reshape(-1,16)
for p in P[:5]:
    x=codes(a,p); y=codes(b,p); m=min(len(x),len(y)); d=(x[:m]==y[:m]).all(1); print('MA khong ngau nhien: moi',len(x),'cu',len(y),'khung giong nhau tu dau', int(np.argmin(d)) if not d.all() else m)
L.vn_close(a); L.vn_close(b)
