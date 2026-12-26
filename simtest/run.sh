# $1 = che do, $2 = ban iOS muon dung (18 hoac 26)
M=$1; export MODE=$M WANT=$2; xcrun simctl list runtimes | grep iOS
ID=$(python3 - <<'P'
import json,subprocess,os
d=json.loads(subprocess.run(['xcrun','simctl','list','devices','available','-j'],capture_output=True,text=True).stdout)['devices']; L=[]
for k,v in d.items():
    if 'iOS' not in k: continue
    ver=k.split('iOS-')[-1].split('-'); 
    for x in v:
        if x['name'].startswith('iPhone 1') and 'Plus' not in x['name'] and 'Max' not in x['name'] and 'e' not in x['name'][-1:]: L.append(([int(z) for z in ver],x['name'],x['udid']))
L.sort(); W=os.environ.get('WANT') or ''; G=[x for x in L if str(x[0][0])==W] or L
print(G[-1][2]); open('may.txt','w').write(f"{G[-1][1]} iOS {'.'.join(map(str,G[-1][0]))}")
P
); echo "MAY $(cat may.txt) $ID"; xcrun simctl boot $ID; xcrun simctl bootstatus $ID | tail -1
APP=$(ls -d build/Build/Products/Debug-iphonesimulator/XaoClip.app); xcrun simctl install $ID "$APP"
for s in microphone photos photos-add camera speech-recognition; do xcrun simctl privacy $ID grant $s vn.xaoclip.app || true; done
dai(){ D=$(xcrun simctl get_app_container $ID vn.xaoclip.app data); mkdir -p "$D/Documents/XaoClip"; cp -c long.mov "$D/Documents/XaoClip/src%3Adai.bin" || cp long.mov "$D/Documents/XaoClip/src%3Adai.bin"; echo "{\"bin\":1,\"type\":\"video/quicktime\",\"name\":\"dai.mov\",\"size\":$(stat -f%z long.mov)}" > "$D/Documents/XaoClip/src%3Adai.json"; }
nhieu(){ D=$(xcrun simctl get_app_container $ID vn.xaoclip.app data); mkdir -p "$D/Documents/XaoClip"; for k in $(seq 1 12); do cp -c d$k.mov "$D/Documents/XaoClip/src%3Ad$k.bin" || cp d$k.mov "$D/Documents/XaoClip/src%3Ad$k.bin"; echo "{\"bin\":1,\"type\":\"video/quicktime\",\"name\":\"d$k.mov\",\"size\":$(stat -f%z d$k.mov)}" > "$D/Documents/XaoClip/src%3Ad$k.json"; done; ls -la "$D/Documents/XaoClip" | tail -4; }
case "$M" in ra*|keo*|vuot*|phat*|quet*|treo*|nha*|np*) for i in $(seq 1 300); do [ -f long.ok ] && break; sleep 3; done; tail -3 long.log; ls -la long.mov; dai;; esac
case "$M" in treo*|nha*|np*) nhieu;; esac
mkdir -p out
case "$M" in np*|ra|treo*) xcrun -sdk iphonesimulator swiftc -O -target $(uname -m)-apple-ios17.0-simulator simtest/dec.swift -o dec 2>/dev/null; echo "=== truoc khi mo app"; uptime; xcrun simctl spawn $ID $PWD/dec $PWD/d1.mov $PWD/d2.mov $PWD/d3.mov $PWD/d4.mov
 (for i in $(seq 1 120); do sleep 6; echo "TOP $(date +%T) $(ps -Ao %cpu,comm -r | sed 1d | head -9 | awk '{n=$2;for(i=3;i<=NF;i++)n=n" "$i;sub(".*/","",n);printf "%s %s | ",$1,substr(n,1,28)}') RSS $(ps -axo rss,comm | grep -E "WebKit.WebContent|WebKit.GPU|XaoClip$" | awk '{n=$2;sub(".*[./]","",n);printf "%s=%dMB ",n,$1/1024}')"; done > top.txt) & ;; esac
case "$M" in nx*|npt|ra|khi*|xn|shd|anh|gpt|ban5*|treo*|nha*|"") python3 -m venv /tmp/v; /tmp/v/bin/pip -q install cryptography; nohup /tmp/v/bin/python simtest/mock.py > mock.log 2>&1 & sleep 40; curl -s 127.0.0.1:8099/v1/models | head -c 200;; esac
case "$M" in
 vuot*|treo*|nha*|doan*) (export TEST_RUNNER_XC_GPT_BASE=http://127.0.0.1:8099; nohup xcodebuild test-without-building -project XaoClip.xcodeproj -scheme XaoClip -destination "platform=iOS Simulator,id=$ID" -derivedDataPath build CODE_SIGNING_ALLOWED=NO > ui.log 2>&1 &)
  case "$M" in treo*|nha*|doanp) nohup bash simtest/canh.sh $ID > canh.log 2>&1 &;; esac;;
 *) SIMCTL_CHILD_XC_GPT_BASE=http://127.0.0.1:8099 xcrun simctl launch $ID vn.xaoclip.app;;
esac
case "$M" in lop*) nohup bash simtest/canhx.sh $ID > canhx.log 2>&1 &;; esac
case "$M" in doi*) nohup bash simtest/canhw.sh $ID > canhx.log 2>&1 &;; esac
CR=""; PN=""
for i in $(seq 1 ${3:-420}); do sleep 7; D=$(xcrun simctl get_app_container $ID vn.xaoclip.app data 2>/dev/null); L=$(find "$D" -name "simlog0.json" 2>/dev/null | head -1)
 if [ -n "$L" ]; then
  NB=$(grep -c "^DOI NEN" "$L"); if [ "$NB" -gt "$(cat bg 2>/dev/null || echo 0)" ]; then echo $NB > bg; xcrun simctl launch $ID com.apple.Preferences; sleep 40; xcrun simctl launch $ID vn.xaoclip.app; fi
  if [ ! -f quay ] && grep -q "^SAN" "$L"; then touch quay; nohup xcrun simctl io $ID recordVideo --codec=h264 --force rec.mov > rec.log 2>&1 & echo $! > rec.pid; fi
  C=$(grep -c "^CHUP" "$L"); if [ "$C" -gt 0 ] && [ ! -f shot$C.jpg ]; then xcrun simctl io $ID screenshot --type=jpeg shot$C.jpg; sips -Z 1300 shot$C.jpg >/dev/null; fi
 fi
 { echo "MAY $(cat may.txt)"; [ -n "$L" ] && grep -v "^ANH" "$L" | tail -60 | cut -c1-1500; [ -f ui.log ] && grep -aE "UIPHA|error|Test Case|Testing" ui.log | tail -14 | cut -c1-300; [ -n "$D" ] && ls "$D/Documents/XaoClip" | grep -E "simlog[1-9]" ; } > now.txt; N=$(md5 -q now.txt)
 if [ "$N" != "$PN" ]; then PN=$N; python3 -c "import json,os;t=open('now.txt',errors='replace').read();d={'name':'log-'+os.environ['MODE']+'-'+os.environ.get('WANT',''),'head_sha':os.environ['GITHUB_SHA'],'status':'in_progress','output':{'title':'log','summary':t[-60000:] or 'x'}};json.dump(d,open('now.json','w'))"
  if [ -z "$CR" ]; then CR=$(curl -s -X POST -H "Authorization: Bearer $GT" -H "Accept: application/vnd.github+json" https://api.github.com/repos/$GITHUB_REPOSITORY/check-runs -d @now.json | python3 -c "import json,sys;print(json.load(sys.stdin).get('id',''))"); else curl -s -o /dev/null -X PATCH -H "Authorization: Bearer $GT" -H "Accept: application/vnd.github+json" https://api.github.com/repos/$GITHUB_REPOSITORY/check-runs/$CR -d @now.json; fi; fi
 if [ -n "$L" ] && grep -qE "^(END|HONG)" "$L"; then break; fi
 if [ -f ui.log ] && grep -aqE "Testing started completed|TEST (SUCCEEDED|FAILED|EXECUTE)" ui.log; then echo "BO CHAM DA XONG"; sleep 4; break; fi
 if ls "$D/Documents/XaoClip" 2>/dev/null | grep -q "simlog1"; then echo "APP DA NAP LAI TRANG"; sleep 5; break; fi
done
[ -f rec.pid ] && { kill -INT $(cat rec.pid); sleep 6; ls -la rec.mov; }
D=$(xcrun simctl get_app_container $ID vn.xaoclip.app data); find "$D" -name "sim*.json" -exec cp {} out/ \;
[ -f dec ] && { echo "=== sau khi thu"; uptime; xcrun simctl spawn $ID $PWD/dec $PWD/d1.mov $PWD/d2.mov $PWD/d3.mov $PWD/d4.mov; }; [ -f top.txt ] && cat top.txt
echo ===LOG; for f in out/simlog*.json; do echo "-- $f"; cat "$f"; echo; done; echo ===MOCK; [ -f mock.log ] && grep -v "^GET" mock.log | tail -60
echo ===UI; [ -f ui.log ] && grep -aE "UIPHA|error|Test Case|Testing|crash" ui.log | tail -50 | cut -c1-400
[ -f canh.log ] && { echo ===TREO; tail -n 400 canh.log | cut -c1-1700; }
[ -f canhx.log ] && { echo ===LUONG; tail -n 900 canhx.log | cut -c1-460; }
echo ===SHOT; for f in shot1.jpg shot2.jpg shot3.jpg shot4.jpg shot5.jpg shot6.jpg shot7.jpg; do [ -f $f ] && base64 -i $f | fold -w 3000 | sed "s/^/MANHINH /"; [ -f $f ] && echo "MANHINH ---"; done
if [ -f rec.mov ] && case "$M" in np*) true;; *) false;; esac; then K=$(grep -m1 "^KHUNG" out/simlog0.json | python3 -c "import re,sys;print(','.join(re.findall(r'[-\d.]+',sys.stdin.read())[:6]))"); swiftc -O simtest/dem.swift -o dem && ./dem rec.mov $K; elif [ -f rec.mov ] && [ -z "$CHUOI" ]; then Y=$(grep -m1 "^SAN" out/simlog0.json | python3 -c "import re,sys;a=re.findall(r'\d+',sys.stdin.read());print(int(a[0])/int(a[1]))"); swiftc -O simtest/slit.swift -o slit && ./slit rec.mov $Y; for k in 0 1 2; do [ -f slit$k.jpg ] && base64 -i slit$k.jpg | fold -w 3000 | sed "s/^/SLIT$k /"; done; fi
echo ===CRASH; ls ~/Library/Logs/DiagnosticReports 2>/dev/null | grep -iE "xaoclip|WebContent" || echo khong co
xcrun simctl spawn $ID launchctl list | grep -i xaoclip || echo APP DA TAT; true
