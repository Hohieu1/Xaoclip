# tải tệp mẫu về thư mục m (đúng bản app đang dùng)
set -e; mkdir -p m; cd m
V=https://huggingface.co/pnnbao-ump/VieNeu-TTS-v3-Turbo/resolve/b5daee790bf7f94da74232259b4d8388dd2b80a7; C=https://huggingface.co/OpenMOSS-Team/MOSS-Audio-Tokenizer-Nano-ONNX/resolve/ceff0d0749bfb3fa2d61149794ec6feef0d1e1ae
for f in tokenizer.json vieneu_prefill.onnx vieneu_decode_step.onnx vieneu_acoustic_cached.onnx vieneu_backbone_shared.data vieneu_v3_heads.npz; do curl -fsSL --retry 4 -o $f $V/onnx_int8/$f; done
for f in moss_audio_tokenizer_decode_step.onnx moss_audio_tokenizer_decode_shared.data moss_audio_tokenizer_decode_full.onnx; do curl -fsSL --retry 4 -o $f $C/$f; done
curl -fsSL --retry 4 -o sea_g2p.bin https://raw.githubusercontent.com/pnnbao97/sea-g2p/2bc1c28968e50f03dd9ce937c0069800306cddef/python/sea_g2p/sea_g2p.bin; ls -la
