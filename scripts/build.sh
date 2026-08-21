#!/bin/bash

declare -A preset_set

preset_set[release]=1
preset_set[debug]=1

set -e

PRESET="${1:-release}"

if [[ -z ${preset_set[$PRESET]} ]]; then
    echo "ERROR: usage is ./scripts/build.sh <preset> (default: release, debug)"
    exit 1
fi

mkdir -p "build/${PRESET}"

echo "INFO: Building '${PRESET}'"

cmake --preset "${PRESET}"
cmake --build "build/${PRESET}"

echo "INFO: Running '${PRESET}'"

if [[ $PRESET == "release" ]]; then
    ./build/release/ducksu-trainer
elif [[ $PRESET == "debug" ]]; then
    ./build/debug/ducksu-trainer
fi
