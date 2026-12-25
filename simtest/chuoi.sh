# $1 = cac che do noi bang dau +, $2 = ban iOS. Dung mot lan, thu lan luot, moi che do mot lan cai moi
export CHUOI=1; APP=$(ls -d build/Build/Products/Debug-iphonesimulator/XaoClip.app); MJ=$(find "$APP" -name mode.js | head -1); echo "tep che do $MJ"
for m in $(echo "$1" | tr '+' ' '); do
 echo "######## $m $(date +%T)"; echo "window.MODE='$m'" > "$MJ"; xcrun simctl terminate booted vn.xaoclip.app 2>/dev/null; xcrun simctl uninstall booted vn.xaoclip.app 2>/dev/null
 pkill -f canh.sh; pkill -f "xcodebuild test"; rm -f top.txt bg quay rec.mov rec.pid rec.log shot*.jpg now.txt now.json ui.log canh.log s.txt slit?.jpg; rm -rf out; bash simtest/run.sh $m $2
done
