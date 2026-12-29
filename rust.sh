set -e
git clone -q https://github.com/pnnbao97/sea-g2p /tmp/sg; cd /tmp/sg; git rev-parse HEAD
rustup target add aarch64-apple-ios aarch64-apple-ios-sim
shasum -a 256 python/sea_g2p/sea_g2p.bin; ls -l python/sea_g2p/sea_g2p.bin
IPHONEOS_DEPLOYMENT_TARGET=16.0 cargo rustc --release --locked --no-default-features --features capi --target aarch64-apple-ios --lib --crate-type staticlib
ls -l target/aarch64-apple-ios/release/*.a
