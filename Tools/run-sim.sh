#!/bin/sh
# Builds the TouchGFX simulator (Linux, in Docker) and runs a script headless.
#   Tools/run-sim.sh Tests/sim/<script>.txt [out-dir] [fs-dir]
# Screenshots and sim.log land in out-dir (default sim-out/<script name>). The
# mock file system is fs-dir (default: a fresh folder each run); pass the same
# one twice to see settings kept between runs.
# Needs the una-app-sim image (see README) and the una-sdk clone beside this repository.
set -e
here=$(cd "$(dirname "$0")/.." && pwd)
sdk=$(cd "$here/../una-sdk" && pwd)
script=${1:?usage: Tools/run-sim.sh SCRIPT [OUT] [FS]}
name=$(basename "$script" .txt)
out=${2:-sim-out/$name}
fs=${3:-sim-out/$name-fs}
[ -n "$3" ] || rm -rf "$here/$fs"
mkdir -p "$here/$out" "$here/$fs"
MSYS_NO_PATHCONV=1 docker run --rm \
    -v "$sdk:/w/una-sdk:ro" -v "$here:/w/una-stroller-running" -e UNA_SDK=/w/una-sdk \
    -e SDL_AUDIODRIVER=dummy -e SDL_VIDEODRIVER=dummy \
    -v unasim-stroller:/w/una-stroller-running/Software/Apps/TouchGFX-GUI/build \
    -w /w/una-stroller-running/Software/Apps/TouchGFX-GUI una-app-sim sh -c "
        make -f simulator/gcc/Makefile -j\$(nproc) >/tmp/make.log 2>&1 || { grep -E 'error|Error' -A3 /tmp/make.log | head -60; exit 9; }
        cd build/bin && ./simulator.out --headless --script /w/una-stroller-running/$script \
            --out /w/una-stroller-running/$out --fs-root /w/una-stroller-running/$fs"
echo "exit $?"
