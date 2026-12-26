# $1 = che do
set -e; M=$1; unzip -oq XaoClip.zip; case "$M" in *cu) cp simtest/cu153.html Web/index.html;; esac; cp simtest/*.js Web/; echo "window.MODE='$M'" > Web/mode.js
python3 - "$M" <<'P'
import sys
M=sys.argv[1]; p='Web/index.html'; s=open(p,encoding='utf8').read(); i=s.rindex('</body>') if '</body>' in s else len(s)
open(p,'w',encoding='utf8').write(s[:i]+'<script src="mode.js"></script><script src="clip.js"></script><script src="hdr.js"></script><script src="num.js"></script><script src="xvmau.js"></script><script src="quet.js"></script><script src="treo.js"></script><script src="np.js"></script><script src="t2.js"></script><script src="xn.js"></script><script src="ra.js"></script><script src="im.js"></script><script src="khi.js"></script><script src="ai162.js"></script><script src="bai.js"></script><script src="doan.js"></script><script src="lop.js"></script><script src="xanh.js"></script><script src="doi.js"></script><script src="sim.js"></script>'+s[i:])
if any(m.startswith(('vuot','treo','nha','doan')) for m in M.split('+')):
    p='project.yml'; s=open(p,encoding='utf8').read(); assert s.count('    scheme: {}\n')==1; s=s.replace('    scheme: {}\n','    scheme:\n      testTargets: [XaoClipUI]\n')
    s=s.rstrip('\n')+'''
  XaoClipUI:
    type: bundle.ui-testing
    platform: iOS
    sources: [simtest/ui]
    dependencies:
      - target: XaoClip
    settings:
      base:
        PRODUCT_BUNDLE_IDENTIFIER: vn.xaoclip.uitest
        TEST_TARGET_NAME: XaoClip
        GENERATE_INFOPLIST_FILE: "YES"
'''
    open(p,'w',encoding='utf8').write(s)
P
brew install xcodegen >/dev/null 2>&1 || true; X=$(ls -d /Applications/Xcode_26*.app 2>/dev/null | sort -V | tail -1); [ -n "$X" ] && sudo xcode-select -s "$X"; xcodebuild -version
case "$M" in *+*|ra*|keo*|vuot*|phat*|quet*|treo*|nha*|np*) nohup bash simtest/long.sh "$M" > long.log 2>&1 & ;; esac
bash get-ort.sh && xcodegen generate
VIEC=build; case "+$M" in *+vuot*|*+treo*|*+nha*|*+doan*) VIEC=build-for-testing;; esac
set +e; xcodebuild -project XaoClip.xcodeproj -scheme XaoClip -configuration Debug -sdk iphonesimulator -destination 'generic/platform=iOS Simulator' -derivedDataPath build CODE_SIGNING_ALLOWED=NO SWIFT_OPTIMIZATION_LEVEL=-O $VIEC > xb.log 2>&1; R=$?
grep -E ": error:|BUILD|Undefined|error: " xb.log | sort -u | tail -40; ls -d build/Build/Products/Debug-iphonesimulator/*.app; exit $R
