import os,subprocess
import numpy as np, soxr
from huggingface_hub import hf_hub_download as dl
os.makedirs('m',exist_ok=True); R='pnnbao-ump/VieNeu-TTS-v3-Turbo'; C='OpenMOSS-Team/MOSS-Audio-Tokenizer-Nano-ONNX'; rv='b5daee790bf7f94da74232259b4d8388dd2b80a7'; cv='ceff0d0749bfb3fa2d61149794ec6feef0d1e1ae'
for f in ['vieneu_prefill.onnx','vieneu_decode_step.onnx','vieneu_acoustic_cached.onnx','vieneu_backbone_shared.data','vieneu_v3_heads.npz','tokenizer.json']: os.link(os.path.realpath(dl(R,'onnx_int8/'+f,revision=rv)),'m/'+f)
for f in ['denoiser.onnx','speaker_encoder.onnx']: os.link(os.path.realpath(dl(R,f,revision=rv)),'m/'+f)
for f in ['moss_audio_tokenizer_decode_step.onnx','moss_audio_tokenizer_decode_shared.data','moss_audio_tokenizer_encode.onnx','moss_audio_tokenizer_encode.data']: os.link(os.path.realpath(dl(C,f,revision=cv)),'m/'+f)
os.link('sg/python/sea_g2p/sea_g2p.bin','m/sea_g2p.bin')

r=np.random.default_rng(1); y=(0.1*np.sin(np.arange(48000*8)*0.02)*(1+np.sin(np.arange(48000*8)*1e-4))+0.01*r.normal(size=48000*8)).astype(np.float32); y.tofile('mau.f32')
for loc in '01': print(subprocess.run(['./chay','m','mau.f32','48000','0',loc,'g.txt'],capture_output=True,text=True).stdout)
y[:48000*4].tofile('mau.f32'); print('4 giay',subprocess.run(['./chay','m','mau.f32','48000','0','1','g.txt'],capture_output=True,text=True).stdout)
