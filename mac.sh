set -e
sysctl -n machdep.cpu.brand_string hw.ncpu hw.memsize; sysctl -a | grep -E "hw.optional.arm.FEAT_(DotProd|I8MM|SME|SME2|BF16|FP16)|hw.perflevel" || true; sw_vers; xcodebuild -version
bash tai.sh
export PATH="$HOME/.cargo/bin:$PATH"; command -v cargo >/dev/null || { curl -fsSL https://sh.rustup.rs | sh -s -- -y --profile minimal; . "$HOME/.cargo/env"; }
git clone -q https://github.com/pnnbao97/sea-g2p sg; cd sg; git checkout -q 2bc1c28968e50f03dd9ce937c0069800306cddef; rustup target add aarch64-apple-ios-sim
cargo rustc -q --release --locked --no-default-features --features capi --lib --crate-type staticlib; IPHONEOS_DEPLOYMENT_TARGET=16.0 cargo rustc -q --release --locked --no-default-features --features capi --target aarch64-apple-ios-sim --lib --crate-type staticlib; cd ..
curl -fsSL https://github.com/microsoft/onnxruntime/releases/download/v1.23.2/onnxruntime-osx-arm64-1.23.2.tgz | tar xz; O=onnxruntime-osx-arm64-1.23.2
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
F="-O3 -std=c++17 -I. -I$O/include"; E="sg/target/release/libsea_g2p_rs.a $O/lib/libonnxruntime.dylib -framework CoreFoundation -framework Accelerate -Wl,-rpath,$PWD/$O/lib"
clang++ $F vi.cpp $E -o vimac; ./vimac; clang++ $F VieNeu.cpp toc.cpp $E -o tocmac; clang++ $F -dynamiclib thu.cpp $E -o libthu.dylib
python3 -m pip install -q --break-system-packages numpy || python3 -m pip install -q numpy; python3 so3.py libthu.dylib
for a in "0 2" "602 16" "603 18" "604 24" "403 16" "803 24"; do echo "== MAC loi, song song: $a"; ./tocmac m g100.txt cau.txt $a 6; done
echo "== MAC nen"; taskpolicy -b ./tocmac m g100.txt cau.txt 604 24 6
