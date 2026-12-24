set -e
case "$1" in *nang*|keo*|treo*|nha*|npn*) N=nang;; *) N=nhe;; esac
swiftc -O simtest/long.swift -o longgen && ./longgen simtest/s1080.mov long.mov $N
case "$1" in treo*|nha*|np*) ./longgen simtest/s1080.mov x.mov nhieu;; esac
touch long.ok
