# Promo video and screenshots

Rule from now on: never show raw 240x240 simulator screenshots in a video or store image.
Upscale them 4x with Real-ESRGAN (anime 6B model) first. That model keeps the text and
arcs smooth without halos. Nearest-neighbour looks blocky, and Lanczos/xBR look soft.

    docker build -t una-video Tools/video
    docker build -t una-video-esr -f Tools/video/Dockerfile.esr Tools/video
    Tools/run-sim.sh Tests/sim/video-run.txt sim-out/video-run
    Tools/run-sim.sh Tests/sim/explore.txt sim-out/video-explore
    # 4x upscale into <shots>/4x (960x960)
    docker run --rm -v "$PWD/sim-out:/i" -v "$PWD/Tools/video:/t" una-video-esr \
        sh -c "python /t/upscale.py /models/anime6b.pth /i/video-run/*.png -o /i/video-run/4x"
    # render (Github/ mounted at /g, this folder at /s/tools, music.wav at /s)
    python music.py /s/music.wav 42
    python render.py land | ffmpeg -f rawvideo -pix_fmt rgb24 -s 1920x1080 -r 30 -i - -i /s/music.wav ... out.mp4

The watch frame is the black UNA Watch render from the SDK Figma kit
(una-sdk/Docs/Templates/Figma-UI-Kit), with the screen placed in its hole.
The music is original, synthesised by music.py.
