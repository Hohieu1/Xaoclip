set -e
case "$1" in *+*|treon*) N=nhe;; *nang*|keo*|treo*|nha*|npn*) N=nang;; *) N=nhe;; esac
swiftc -O simtest/long.swift -o longgen && ./longgen simtest/s1080.mov long.mov $N
case "$1" in *+*|np|npm|np[0-9]*|treon*) ./longgen simtest/s1080.mov x.mov nhieu nhe2;; npn*|treo*|nha*) ./longgen simtest/s1080.mov x.mov nhieu;; t2*) ./longgen simtest/s1080.mov x.mov nhieu nhe2;; esac
touch long.ok
