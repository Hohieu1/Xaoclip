set -e
lscpu | grep -i "model name\|flags\|^CPU(s)" | cut -c1-400; bash tai.sh; mkdir -p fp; for f in vieneu_prefill.onnx vieneu_acoustic_cached.onnx vieneu_backbone_shared.data; do curl -fsSL --retry 4 -o fp/$f https://huggingface.co/pnnbao-ump/VieNeu-TTS-v3-Turbo/resolve/b5daee790bf7f94da74232259b4d8388dd2b80a7/onnx_update/$f; done
curl -fsSL https://github.com/microsoft/onnxruntime/releases/download/v1.23.2/onnxruntime-linux-aarch64-1.23.2.tgz | tar xz; git clone -q https://github.com/pnnbao97/sea-g2p sg; cd sg; git checkout -q 2bc1c28968e50f03dd9ce937c0069800306cddef; cargo rustc -q --release --locked --no-default-features --features capi --lib --crate-type staticlib 2>/dev/null; cd ..
cat > cau.txt <<'T'
Trời ơi cái hồ nhà mình hôm qua đục ngầu luôn.
Hoá ra là tại mình lắp máy lọc quá yếu.
Con này nhỏ xíu mà hút khoẻ lắm nha.
Vừa lọc nước, vừa thổi oxy cho cá luôn.
Gắn giác hút lên thành kính là dính chắc.
Chạy cả đêm mà êm ru, không nghe gì hết.
Sáng ra nhìn nước trong veo, cá bơi khoẻ hẳn.
Ai nuôi cá mà lười thay nước thì xem thử nha.
cat > cau.txt <<'T'
Trời ơi cái hồ nhà mình hôm qua đục ngầu luôn.
Hoá ra là tại mình lắp máy lọc quá yếu.
Con này nhỏ xíu mà hút khoẻ lắm nha.
Vừa lọc nước, vừa thổi oxy cho cá luôn.
Gắn giác hút lên thành kính là dính chắc.
Chạy cả đêm mà êm ru, không nghe gì hết.
Sáng ra nhìn nước trong veo, cá bơi khoẻ hẳn.
Ai nuôi cá mà lười thay nước thì xem thử nha.
T
O=onnxruntime-linux-aarch64-1.23.2; F="-O3 -std=c++17 -D_Nullable= -D_Nonnull= -I. -I$O/include"; E="sg/target/release/libsea_g2p_rs.a $O/lib/libonnxruntime.so -lpthread -ldl -lm -Wl,-rpath,$PWD/$O/lib"
g++ $F vi.cpp $E -o vilin; ./vilin; g++ $F VieNeu.cpp toc.cpp $E -o toc; g++ $F -fPIC -shared thu.cpp $E -o libthu.so; pip install -q numpy onnxruntime==1.23.2; python so3.py libthu.so fp
V=https://huggingface.co/pnnbao-ump/VieNeu-TTS-v3-Turbo/resolve/b5daee790bf7f94da74232259b4d8388dd2b80a7; C=https://huggingface.co/OpenMOSS-Team/MOSS-Audio-Tokenizer-Nano-ONNX/resolve/ceff0d0749bfb3fa2d61149794ec6feef0d1e1ae; curl -fsSL -o m/denoiser.onnx $V/denoiser.onnx; curl -fsSL -o m/speaker_encoder.onnx $V/speaker_encoder.onnx; for f in moss_audio_tokenizer_encode.onnx moss_audio_tokenizer_encode.data; do curl -fsSL -o m/$f $C/$f; done
pip install -q faster-whisper soxr
for a in "0 2" "602 16" "603 18" "604 24" "403 16" "803 24"; do echo "== ARM loi, song song: $a"; ./toc m g100.txt cau.txt $a 6; done
python chatluong.py
