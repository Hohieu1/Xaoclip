set -e
S=1080:1920; B=14M; case "$1" in *4*) S=2160:3840; B=45M;; esac
ffmpeg -y -loglevel error -i simtest/keo.mp4 -vf "scale=$S:flags=bicubic,noise=alls=9:allf=t,transpose=2,format=yuv420p" -c:v libx265 -preset ultrafast -x265-params "log-level=error:keyint=30:min-keyint=30:scenecut=0:bframes=2" -b:v $B -tag:v hvc1 -an s.mov
ffmpeg -y -loglevel error -display_rotation -90 -stream_loop 31 -i s.mov -f lavfi -t 256 -i sine=440:r=48000 -map 0:v -map 1:a -c:v copy -c:a aac -tag:v hvc1 long.mov
ffprobe -v error -show_entries stream=codec_name,width,height,nb_frames -of compact long.mov
touch long.ok
