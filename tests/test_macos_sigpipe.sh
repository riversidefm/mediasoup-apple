#!/bin/bash
set -euo pipefail

root="$(cd "$(dirname "$0")/.." && pwd)"
src="$root/Mediasoup/dependencies/webrtc/src"
frameworks="$root/bin/mac"
binary="$root/build/macos_sigpipe"

mkdir -p "$root/build"
xcrun --sdk macosx clang++ -arch arm64 -std=c++17 -DNDEBUG -DWEBRTC_POSIX -DWEBRTC_MAC \
    -I"$src" -isystem "$src/third_party/abseil-cpp" \
    -F"$frameworks" -framework WebRTC -Wl,-rpath,"$frameworks" \
    "$root/tests/macos_sigpipe.cc" -o "$binary"

# Each send runs in its own process so a fatal SIGPIPE fails that case.
status=0
for test in closed-peer tcp udp; do
    echo "Testing WebRTC SIGPIPE handling ($test)"
    "$binary" "$test" || {
        echo "WebRTC $test failed with exit status $?" >&2
        status=1
    }
done
exit "$status"
