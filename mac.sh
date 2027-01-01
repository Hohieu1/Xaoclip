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
clang++ -O2 -std=c++17 -I. -I$O/include VieNeu_tg.cpp toc.cpp sg/target/release/libsea_g2p_rs.a $O/lib/libonnxruntime.dylib -framework CoreFoundation -Wl,-rpath,$PWD/$O/lib -o tocmac
for a in "1 1" "1 2"; do echo "== MAC luong, song song: $a"; ./tocmac m g100.txt cau.txt $a; done
echo "== MAC nen (E core)"; taskpolicy -b ./tocmac m g100.txt cau.txt 1 2 || true
echo "== MAC malloc nano tat"; MallocNanoZone=0 ./tocmac m g100.txt cau.txt 1 1
# đúng thư viện của bản iPhone, chạy trong iPhone giả lập
curl -fsSL -o o.zip https://api.nuget.org/v3-flatcontainer/microsoft.ml.onnxruntime/1.23.2/microsoft.ml.onnxruntime.1.23.2.nupkg; unzip -qo o.zip 'runtimes/ios/*' -d n; unzip -qo n/runtimes/ios/native/onnxruntime.xcframework.zip -d f; X=$(find f -name onnxruntime.xcframework -type d | head -1); ls $X; find $X -maxdepth 3 | head -40
L=$(ls -d $X/ios-arm64*simulator/onnxruntime.framework 2>/dev/null | head -1); [ -n "$L" ] || L=$(ls -d $X/ios-arm64*simulator | head -1); echo "LIB $L"; file $L/onnxruntime || true
xcrun -sdk iphonesimulator clang++ -target arm64-apple-ios16.0-simulator -Os -std=c++17 -I. -F$(dirname $L) -I$L/Headers VieNeu_tg.cpp toc.cpp sg/target/aarch64-apple-ios-sim/release/libsea_g2p_rs.a $L/onnxruntime -framework Foundation -framework CoreML -framework CoreFoundation -o tocsim
U=$(xcrun simctl list devices available -j | python3 -c "import json,sys; d=json.load(sys.stdin)['devices']; L=[(k,x['udid'],x['name']) for k,v in d.items() if 'iOS' in k for x in v if x['name'].startswith('iPhone')]; L.sort(); print(L[-1][1])"); xcrun simctl boot $U; xcrun simctl bootstatus $U -b | tail -2
for a in "1 1" "1 2"; do echo "== IOS gia lap: $a"; xcrun simctl spawn $U $PWD/tocsim $PWD/m $PWD/g100.txt $PWD/cau.txt $a; done
