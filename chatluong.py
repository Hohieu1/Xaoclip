import ctypes as C, numpy as np, sys, os, time, re, unicodedata, collections
L=C.CDLL(os.path.abspath('libthu.so')); F=lambda a:a.ctypes.data_as(C.POINTER(C.c_float)); I=lambda a:a.ctypes.data_as(C.POINTER(C.c_int32)); L.vn_open.restype=C.c_void_p; L.vn_say.restype=C.c_int64
L.vn_say.argtypes=[C.c_void_p,C.c_char_p,C.POINTER(C.c_float),C.POINTER(C.c_int32),C.c_int,C.c_float,C.c_float,C.c_uint32,C.POINTER(C.POINTER(C.c_float)),C.c_char_p,C.c_int]
e=C.create_string_buffer(400); H={'cu':C.c_void_p(L.vn_open(b'm',0,e,400)),'moi':C.c_void_p(L.vn_open(b'm',403,e,400))}
def giong(f): v=open(f).read().split(); return np.array(v[:192],np.float32),np.array(v[193:],np.int32).copy()
G={'g59':giong('g59.txt'),'g100':giong('g100.txt')}
T=[x for x in open('cau40.txt').read().split('\n') if x]
from concurrent.futures import ThreadPoolExecutor
def doc(h,g,t,temp,seed):
    spk,cd=G[g]; p=C.POINTER(C.c_float)(); er=C.create_string_buffer(400); n=L.vn_say(H[h],t.encode(),F(spk),I(cd),len(cd)//16,1.0,temp,seed,C.byref(p),er,400)
    if n<0: print('LOI',er.value); return np.zeros(4800,np.float32)
    return np.ctypeslib.as_array(p,(n,)).copy()
def f0(w):
    x=w[::6].astype(np.float64); sr=8000; n=320; h=80; R=[]
    for i in range(0,len(x)-n*2,h):
        a=x[i:i+n*2]; a=a-a.mean(); en=(a**2).mean()
        if en<1e-5: continue
        r=np.fft.irfft(np.abs(np.fft.rfft(a,2048))**2)[:n]; r=r/r[0]; lo,hi=int(sr/400),int(sr/80); k=lo+int(r[lo:hi].argmax())
        if r[k]>0.55: R.append(sr/k)
    return np.array(R)
nz=lambda t: re.sub(r'[^\w\s]',' ',unicodedata.normalize('NFC',t.lower())).split()
def wer(a,b):
    d=list(range(len(b)+1))
    for i,x in enumerate(a):
        p=d[:]; d[0]=i+1
        for j,y in enumerate(b): d[j+1]=min(p[j+1]+1,d[j]+1,p[j]+(x!=y))
    return d[-1],len(a)
from faster_whisper import WhisperModel
M=WhisperModel('deepdml/faster-whisper-large-v3-turbo-ct2',device='cpu',compute_type='int8',cpu_threads=4)
import soxr
def spk(w):
    s=np.zeros(192,np.float32); c=np.zeros(200*16,np.int32); n=L.vn_clone(b'm',F(w),C.c_int64(len(w)),48000,0,0,F(s),I(c),200,e,400); return s
cos=lambda a,b: float((a*b).sum()/np.linalg.norm(a)/np.linalg.norm(b))
for h,g,temp in (('cu','g59',.8),('moi','g59',.8),('cu','g100',.8),('moi','g100',.8),('moi','g59',.6),('moi','g59',1.0),('moi','g59',1.15)):
    t0=time.time()
    with ThreadPoolExecutor(18 if h=='moi' else 2) as ex: W=list(ex.map(lambda k: doc(h,g,T[k],temp,1000+k),range(len(T))))
    t1=time.time(); er=tot=0; xau=[]
    for t,w in zip(T,W):
        s,_=M.transcribe(soxr.resample(w,48000,16000),language='vi',beam_size=3,condition_on_previous_text=False); o=' '.join(x.text for x in s); a,b=wer(nz(t),nz(o)); er+=a; tot+=b
        if a>2: xau.append((a,t,o.strip()))
    S=[]; P=[]
    for w in W:
        f=f0(w)
        if len(f)>10: q=12*np.log2(f/np.median(f)); q=q[np.abs(q)<12]; S.append(q.std()); P.append(np.percentile(q,95)-np.percentile(q,5))
    big=np.concatenate(W[:6]); cs=cos(spk(big[:48000*10].copy()),G[g][0]); D=sum(len(w) for w in W)/48000
    print(f'CHAT loi {h} giong {g} nhiet {temp}: sai chu {er}/{tot} = {100*er/tot:.1f}% | giong mau {cs:.3f} | len xuong giong (nua cung) lech chuan {np.mean(S):.2f} bien do {np.mean(P):.2f} | dai {D:.1f}s doc {t1-t0:.1f}s',flush=True)
    for x in xau[:6]: print('   XAU',x)
