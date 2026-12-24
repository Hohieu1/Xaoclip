set -e
swiftc -O simtest/long.swift -o longgen && ./longgen simtest/s1080.mov long.mov
touch long.ok
