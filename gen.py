import numpy as np, wave, subprocess
w=wave.open('sp0.wav'); s=np.frombuffer(w.readframes(w.getnframes()),np.int16)/32768.; s=np.concatenate([np.zeros(24000),s,np.zeros(72000),s,np.zeros(48000)]); n=len(s); t=np.arange(n)/48000
b=np.zeros(n)
for i in range(0,n,24000):
    j=(i//24000)%4; e=np.exp(-3*(t[i:i+24000]-t[i])); 
    for f in [[220,277,330],[196,247,294],[175,220,262],[165,208,247]][j]: b[i:i+24000]+=.09*e*(np.sin(2*np.pi*f*t[i:i+24000])+.4*np.sin(4*np.pi*f*t[i:i+24000]))
    b[i:i+2400]+=.2*np.exp(-np.arange(2400)/300)[:n-i]*np.random.randn(2400)
b+=.02*np.random.randn(n); s*=.5/np.abs(s).max()
def o(f,x):
    w=wave.open(f,'wb'); w.setnchannels(2); w.setsampwidth(2); w.setframerate(48000); w.writeframes((np.stack([x,x],1).clip(-1,1)*32767).astype(np.int16).tobytes())
o('speech.wav',s);o('bg.wav',b);o('mix.wav',s+b)
