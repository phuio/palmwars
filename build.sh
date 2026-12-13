#!/bin/sh
# Build dist/Palmwars2.prc with the prc-tools-remix container image.
#   ./build.sh                      build locally (podman or docker, amd64 image)
#   PALM_BUILD_HOST=user@host ./build.sh   build on a remote Linux host over ssh
set -e
cd "$(dirname "$0")"
IMAGE=docker.io/tomari/prc-tools-remix:latest
if [ -n "$PALM_BUILD_HOST" ]; then
    rsync -a --delete --exclude .git --exclude build --exclude dist ./ "$PALM_BUILD_HOST:palmwars-build/"
    ssh "$PALM_BUILD_HOST" "cd palmwars-build && podman run --rm -v \$PWD:/work -w /work $IMAGE make all"
    mkdir -p dist && scp -q "$PALM_BUILD_HOST:palmwars-build/dist/Palmwars2.prc" dist/
else
    RUN=$(command -v podman || command -v docker)
    "$RUN" run --rm --platform linux/amd64 -v "$PWD:/work" -w /work $IMAGE make all
fi
ls -l dist/Palmwars2.prc
