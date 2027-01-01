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
g++ $F vi.cpp $E -o vilin; ./vilin; g++ $F VieNeu.cpp toc.cpp $E -o toc; g++ $F -fPIC -shared thu.cpp $E -o libthu.so; pip install -q numpy onnxruntime==1.23.2
g++ $F -DVN_THU VieNeu.cpp toc.cpp $E -o tocthu
echo "== duong cu khi loi moi hong"; VN_HONG=1 ./tocthu m g100.txt cau.txt 404 2 1; VN_HONG=1 ./tocthu m g100.txt cau.txt 404 20 1; echo "== loi moi, dung nhu app"; ./tocthu m g100.txt cau.txt 404 20 6; ./tocthu m g100.txt cau.txt 604 18 6; ./tocthu m g100.txt cau.txt 804 32 6
