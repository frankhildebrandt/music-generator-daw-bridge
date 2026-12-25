#!/bin/sh
# Fetch the pinned SDKs and only those of their parts that the build uses.
set -eu
cd "$(dirname "$0")/.."

git submodule update --init --depth 1
git -C external/ARA_SDK submodule update --init --depth 1 ARA_API ARA_Library ARA_Examples
git -C external/ARA_SDK/ARA_Examples submodule update --init --depth 1
git -C external/vst3sdk submodule update --init --depth 1 base cmake pluginterfaces public.sdk vstgui4
