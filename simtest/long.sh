set -e
case "$1" in *nang*|keo*) N=nang;; *) N=nhe;; esac
swiftc -O simtest/long.swift -o longgen && ./longgen simtest/s1080.mov long.mov $N
touch long.ok
