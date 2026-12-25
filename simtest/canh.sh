# lay mau luong chinh cua tien trinh trang moi vai giay: xem no dang ban viec gi
ID=$1; L=""; k=0
while true; do sleep 1; D=$(xcrun simctl get_app_container $ID vn.xaoclip.app data 2>/dev/null); L="$D/Documents/XaoClip/simlog0.json"; [ -f "$L" ] && grep -q "^MO DU AN" "$L" && break; done
while [ $k -lt 90 ]; do k=$((k+1)); grep -q "^END" "$L" && exit 0
 P=$(ps -axo pid=,%cpu=,command= | grep "WebKit.WebContent" | grep -v grep | sort -k2 -rn | head -1 | awk '{print $1}'); [ -z "$P" ] && { echo "khong thay tien trinh trang"; ps -axo pid=,command= | grep -i webkit | grep -v grep | head -5 | cut -c1-200; sleep 5; continue; }
 sample $P 1 4 -mayDie -file s.txt >/dev/null 2>&1; echo "@@ $(date +%T) $(grep "^CHAM\|^DUNG\|^SUA\|^CAC" "$L" | tail -1 | cut -c1-40)"; python3 simtest/mau.py s.txt; sleep 1.5; done
