#!/bin/bash

fps=$2
frame_width=$3
frame_height=$4

if [ -z "$fps" ]; then
    fps="30"
fi

if [ -z "$frame_width" ]; then
#    frame_width="7680"
    # frame_width="3840"
    # frame_width="2560"
    # frame_width="1920"
    frame_width="1280"
    # frame_width="640"
fi

if [ -z "$frame_height" ]; then
#    frame_height="4320"
    # frame_height="2160"
    # frame_height="1440"
    # frame_height="1080"
    frame_height="720"
    # frame_height="480"
fi

echo "FPS: $fps"
echo "Frame width: $frame_width"
echo "Frame height: $frame_height"


# sleep 2
echo "Compiling client..."
g++ ./src/client/main_local.cc  -o ./bin/main \
    `pkg-config --cflags --libs opencv`  \
    `pkg-config --cflags --libs libavcodec libavformat libavutil libswscale` \
    -luvgrtp \
    -I./src \
    -I../json/include # https://github.com/nlohmann/json


echo "Running client..."
./bin/main \
    $fps \
    $frame_width \
    $frame_height
