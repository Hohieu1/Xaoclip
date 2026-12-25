# cu vai giay ghi lai app dang ban viec gi, kem dong nhat ky moi nhat
ID=$1; k=0; while [ $k -lt 150 ]; do k=$((k+1)); sleep 4; D=$(xcrun simctl get_app_container $ID vn.xaoclip.app data 2>/dev/null); L="$D/Documents/XaoClip/simlog0.json"; [ -f "$L" ] || continue; grep -q "^END" "$L" && exit 0
 T=$(tail -1 "$L" | cut -c1-60); case "$T" in "BAT DAU"*) ;; *) continue;; esac
 P=$(ps -axo pid=,command= | grep "XaoClip.app/XaoClip" | grep -v grep | head -1 | awk '{print $1}'); [ -z "$P" ] && { echo "khong thay app"; continue; }
 sample $P 1 10 -mayDie -file sx.txt >/dev/null 2>&1; echo "@@ $(date +%T) $T"; python3 simtest/luong.py sx.txt; done
