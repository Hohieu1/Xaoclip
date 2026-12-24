# canh trang: luong chinh khong tra loi qua 3 giay thi chup lai no dang dung o dau
ID=$1; n=0
while true; do sleep 1; D=$(xcrun simctl get_app_container $ID vn.xaoclip.app data 2>/dev/null); F="$D/Documents/XaoClip/nhip.json"; [ -f "$F" ] || continue
 A=$(( $(date +%s) - $(stat -f %m "$F") )); [ $A -lt 4 ] && continue; grep -q "^END" "$D/Documents/XaoClip/simlog0.json" 2>/dev/null && exit 0; n=$((n+1)); [ $n -gt 5 ] && exit 0
 echo "TREO lan $n: $A giay khong tra loi, $(date +%T)"; for P in $(pgrep -f "WebKit.WebContent|WebKit.GPU|XaoClip.app/XaoClip"); do C=$(ps -o command= -p $P | sed 's/.*\///' | cut -c1-40); echo "--- $C $P cpu $(ps -o %cpu= -p $P)"; sample $P 1 -mayDie -file s.txt >/dev/null 2>&1; awk '/Call graph/{f=1} f' s.txt | head -46 | cut -c1-230; done; sleep 6; done
