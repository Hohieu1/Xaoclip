# thu: chon khuc mau len xuong giong nhieu thi giong tao ra co nhan nha hon khong
import ctypes as C, numpy as np, os, sys, time, re, unicodedata
from concurrent.futures import ThreadPoolExecutor
L=C.CDLL(os.path.abspath('libthu.so')); F=lambda a:a.ctypes.data_as(C.POINTER(C.c_float)); I=lambda a:a.ctypes.data_as(C.POINTER(C.c_int32)); L.vn_open.restype=C.c_void_p; L.vn_say.restype=C.c_int64
L.vn_say.argtypes=[C.c_void_p,C.c_char_p,C.POINTER(C.c_float),C.POINTER(C.c_int32),C.c_int,C.c_float,C.c_float,C.c_uint32,C.POINTER(C.POINTER(C.c_float)),C.c_char_p,C.c_int]
L.vn_clone.argtypes=[C.c_char_p,C.POINTER(C.c_float),C.c_int64,C.c_int,C.c_int,C.c_int,C.POINTER(C.c_float),C.POINTER(C.c_int32),C.c_int,C.c_char_p,C.c_int]
e=C.create_string_buffer(400); H=C.c_void_p(L.vn_open(b'm',604,e,400)); print('mo',e.value)
def giong(f): v=open(f).read().split(); return np.array(v[:192],np.float32),np.array([int(float(x)) for x in v[193:]],np.int32).copy()
def doc(g,t,temp,seed):
    spk,cd=g; p=C.POINTER(C.c_float)(); er=C.create_string_buffer(400); n=L.vn_say(H,t.encode(),F(spk),I(cd),len(cd)//16,1.0,temp,seed,C.byref(p),er,400)
    if n<0: print('LOI',er.value); return np.zeros(4800,np.float32)
    return np.ctypeslib.as_array(p,(n,)).copy()
def dococ(g,T,temp,seed):
    with ThreadPoolExecutor(20) as ex: return list(ex.map(lambda k: doc(g,T[k],temp,seed+k),range(len(T))))
def f0(w): # cu 10 ms mot so, 0 la khong co tieng
    x=w[::6].astype(np.float64); sr=8000; n=320; h=80; R=[]
    for i in range(0,len(x)-n*2,h):
        a=x[i:i+n*2]; a=a-a.mean(); en=(a**2).mean(); v=0
        if en>=1e-5:
            r=np.fft.irfft(np.abs(np.fft.rfft(a,2048))**2)[:n]; r=r/r[0]; lo,hi=int(sr/400),int(sr/80); k=lo+int(r[lo:hi].argmax())
            if r[k]>0.55: v=sr/k
        R.append(v)
    return np.array(R)
def tan(f): # do len xuong giong, nua cung
    f=f[f>0]
    if len(f)<20: return 0
    q=12*np.log2(f/np.median(f)); q=q[np.abs(q)<12]; return q.std()
def to(w):
    h=480; n=len(w)//h; r=20*np.log10(np.sqrt((w[:n*h].reshape(n,h)**2).mean(1))+1e-6); r=r[r>r.max()-35]; return r.std()
KE=["Trời ơi cả nhà ơi, mình không tin nổi luôn đó!","Hôm nay mình ngồi dọn lại cái kệ.","Ủa, sao mà nó sạch dữ vậy ta?","Mình để nó ở góc nhà, cắm điện vào là chạy.","Nhìn nè, nhìn nè, nước trong veo luôn!","Cái này mình mua từ tháng trước.","Ôi giời ơi, sao giờ mình mới biết tới món này chứ!","Trong hộp có một máy, một dây và tờ hướng dẫn.","Mà khoan, chưa hết đâu nha, phần hay nhất nằm ở đây nè!","Thân máy làm bằng nhựa màu trắng.","Thiệt luôn hả trời, đổ một phát là hết sạch!","Mình dùng mỗi tuần hai lần.","Ai mà lười như mình thì mê liền, khỏi phải nghĩ!","Dây dài khoảng một mét rưỡi.","Đỉnh thật sự, mình mê quá trời quá đất luôn!","Nút bấm nằm ở mặt bên.","Có ai từng bị như mình chưa, dọn hoài mà vẫn bẩn?","Buổi tối mình tắt đi cho yên.","Wow, nhìn khác hẳn lúc nãy luôn kìa!","Mình cất nó vào ngăn tủ dưới.","Ê, lại đây coi cái này nè, hay lắm!","Nó nặng chừng nửa ký.","Má ơi, hồi xưa mà có cái này thì đỡ khổ biết bao nhiêu!","Xong rồi thì lau khô bằng khăn."]
T=[x for x in open('cau40.txt').read().split('\n') if x][:24]
def lap(W,g=0.25): z=np.zeros(int(g*48000),np.float32); return np.concatenate([y for w in W for y in (w,z)])
def clone(x):
    s=np.zeros(192,np.float32); c=np.zeros(200*16,np.int32); er=C.create_string_buffer(400); x=np.ascontiguousarray(x,np.float32); n=L.vn_clone(b'm',F(x),len(x),48000,1,1,F(s),I(c),200,er,400)
    if n<0: print('LOI clone',er.value); return None
    return s,c[:n*16].copy()
nz=lambda t: re.sub(r'[^\w\s]',' ',unicodedata.normalize('NFC',t.lower())).split()
def wer(a,b):
    d=list(range(len(b)+1))
    for i,x in enumerate(a):
        p=d[:]; d[0]=i+1
        for j,y in enumerate(b): d[j+1]=min(p[j+1]+1,d[j]+1,p[j]+(x!=y))
    return d[-1],len(a)
cos=lambda a,b: float((a*b).sum()/np.linalg.norm(a)/np.linalg.norm(b)); KQ={}; CH=[]
for v in ('truc_ly','hai_dang','quang_son','doan_trang'):
    g=giong(f'g_{v}.txt'); t0=time.time(); W=dococ(g,KE,1.0,50); x=lap(W); f=f0(x); N=int(8*100); D=(len(f)-N)//25
    # cac khuc 8 giay, bat dau o dau cau
    bd=np.cumsum([0]+[len(w)+12000 for w in W[:-1]])/480; C8=[(tan(f[int(b):int(b)+N]),int(b)) for b in bd if b+N<=len(f)+20]; C8s=sorted(C8); flat,song=C8s[0],C8s[-1]; dau=C8[0]
    print(f'NGUON {v}: dai {len(x)/48000:.0f}s, len xuong ca bai {tan(f):.2f} | khuc dau {dau[0]:.2f} | deu nhat {flat[0]:.2f} | song nhat {song[0]:.2f}',flush=True)
    for ten,(st,b) in (('dau',dau),('deu',flat),('song',song)):
        m=clone(x[b*480:b*480+8*48000])
        if m is None: continue
        o=dococ(m,T,.8,900); y=lap(o); q=f0(y); tb=np.mean([tan(f0(w)) for w in o]); KQ.setdefault(ten,[]).append((st,tan(q),tb,to(y),sum(len(w) for w in o)/48000,cos(m[0],g[0]))); CH.append((v,ten,o)); print(f'  MAU {ten}: mau {st:.2f} -> doc ra: ca bai {tan(q):.2f}, tung cau {tb:.2f}, to nho {to(y):.2f} dB, dai {sum(len(w) for w in o)/48000:.1f}s, giong goc {cos(m[0],g[0]):.3f} [{time.time()-t0:.0f}s]',flush=True)
for k,v in KQ.items(): print('TONG',k,' '.join(f'{z:.2f}' for z in np.mean(np.array(v),0)),flush=True)
for temp in (.6,.8,1.0,1.15):
    R=[]
    for v in ('truc_ly','hai_dang','quang_son','doan_trang'): o=dococ(giong(f'g_{v}.txt'),T,temp,300); R.append((np.mean([tan(f0(w)) for w in o]),to(lap(o))))
    print('NHIET',temp,np.round(np.mean(R,0),2),flush=True)
from faster_whisper import WhisperModel
import soxr
M=WhisperModel('deepdml/faster-whisper-large-v3-turbo-ct2',device='cpu',compute_type='int8',cpu_threads=4); E={}
for v,ten,o in CH:
    if ten=='deu' or v in ('quang_son',): continue
    er=tot=0
    for t,w in zip(T,o): s,_=M.transcribe(soxr.resample(w,48000,16000),language='vi',beam_size=1,condition_on_previous_text=False); a,b=wer(nz(t),nz(' '.join(z.text for z in s))); er+=a; tot+=b
    E.setdefault(ten,[0,0]); E[ten][0]+=er; E[ten][1]+=tot; print('CHU',v,ten,er,tot,flush=True)
print('CHU TONG',E)
