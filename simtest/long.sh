set -e
case "$1" in ra*) export LAP=96;; esac
case "$1" in *+*|treon*) N=nhe;; *nang*|keo*|treo*|nha*|npn*) N=nang;; *) N=nhe;; esac
swiftc -O simtest/long.swift -o longgen && cp simtest/nhe2.mov nhe2.mov; ./longgen simtest/s1080.mov long.mov $N
case "$1" in *+*|np|npm|npt|np[0-9]*|treon*) ./longgen simtest/s1080.mov x.mov nhieu;; npn*|treo*|nha*) rm -f nhe2.mov; ./longgen simtest/s1080.mov x.mov nhieu;; t2*) ./longgen simtest/s1080.mov x.mov nhieu;; esac
touch long.ok
