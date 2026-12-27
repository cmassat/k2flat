#!/bin/sh
set -eu
# A picture of the K2's monitor from the webcam:  tools/shot.sh [out.jpg]
# K2_CAM is the camera. K2_CROP=W:H:X:Y is the monitor within its 1920x1080 picture:
# set it again if the camera is moved.
ffmpeg -hide_banner -loglevel error -y -f v4l2 -input_format mjpeg -video_size 1920x1080 \
    -i "${K2_CAM:-/dev/v4l/by-id/usb-046d_Logitech_Webcam_C930e_0A4C49AE-video-index0}" \
    -vf "select=gte(n\,30),crop=${K2_CROP:-1300:1000:480:40},scale=960:-1" -frames:v 1 -q:v 3 "${1:-shot.jpg}"
