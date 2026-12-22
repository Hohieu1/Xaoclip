import numpy as np, wave
def r(f):
    w=wave.open(f); return np.frombuffer(w.readframes(w.getnframes()),np.int16).reshape(-1,w.getnchannels())[:,0]/32768.
s,b,m,v,k=[r(x) for x in('speech.wav','bg.wav','mix.wav','v.wav','m.wav')]; n=min(map(len,(s,b,m,v,k))); s,b,m,v,k=[a[:n] for a in(s,b,m,v,k)]
db=lambda a,c:10*np.log10((a@a)/((a-c)@(a-c)))
print('len',n,len(r('mix.wav'))); print('SNR giong: truoc %.1f sau %.1f dB'%(db(s,m),db(s,v))); print('SNR nhac: truoc %.1f sau %.1f dB'%(db(b,m),db(b,k)))
q=np.abs(s)<1e-3; W=4800; g=[i for i in range(0,n-W,W) if np.abs(s[i:i+W]).max()<2e-3]
e=lambda a:np.sqrt(np.mean([np.mean(a[i:i+W]**2) for i in g])); print('khoang im: %d, nen %.4f -> con %.5f (%.1f dB)'%(len(g),e(m),e(v),20*np.log10(e(v)/e(m)+1e-9)))
