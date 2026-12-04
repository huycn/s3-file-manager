#!/usr/bin/env bash
# Build the prebuilt Arch Linux archive that the AUR package s3-file-manager-qt6-bin
# installs: s3-file-manager-<version>-arch-x86_64.tar.zst, holding usr/ as installed.
# Runs as root in an archlinux container (.github/workflows/release.yml):
#
#   packaging/arch/build-prebuilt.sh deps
#   packaging/arch/build-prebuilt.sh build <out dir> [version]
#
# Updates come from the AUR, so the app's own update check is off (S3FM_UPDATE_CHECK).
# Qt, QtKeychain and qrencode come from Arch (shared, as the AUR package's depends say).
# The AWS SDK is linked statically (scripts/build-aws-sdk.sh, cached in $AWS_SDK_PREFIX):
# its Arch libraries have unversioned sonames, so an SDK update could break this binary.
set -euo pipefail

root=$(cd "$(dirname "$0")/../.." && pwd)
AWS_SDK_PREFIX=${AWS_SDK_PREFIX:-/opt/aws-sdk-static}
BUILD_DIR=${BUILD_DIR:-/tmp/s3fm-arch}

case "${1:-}" in
deps)
    pacman -Syu --noconfirm --needed base-devel git cmake ninja curl openssl zlib \
        qt6-base qt6-svg qt6-tools qtkeychain-qt6 qrencode
    ;;
build)
    out=${2:?usage: $0 build <out dir> [version]}
    version=${3:-$(sed -n 's/^ *VERSION \([0-9.]*\)$/\1/p' "$root/CMakeLists.txt" | head -1)}
    # Build like an Arch package: makepkg's hardening and linker flags (full RELRO,
    # --as-needed, fortify, stack clash protection), for the static SDK too.
    # shellcheck source=/dev/null
    source /etc/makepkg.conf
    export CFLAGS CXXFLAGS LDFLAGS
    if [[ ! -f "$AWS_SDK_PREFIX/lib/cmake/AWSSDK/AWSSDKConfig.cmake" ]]; then
        "$root/scripts/build-aws-sdk.sh" "$AWS_SDK_PREFIX" "$BUILD_DIR/aws"
    fi
    cmake -S "$root" -B "$BUILD_DIR/build" -G Ninja \
        -DCMAKE_BUILD_TYPE=Release \
        -DCMAKE_INSTALL_PREFIX=/usr \
        -DCMAKE_PREFIX_PATH="$AWS_SDK_PREFIX" \
        -DS3FM_FETCH_QTKEYCHAIN=OFF \
        -DS3FM_UPDATE_CHECK=OFF
    cmake --build "$BUILD_DIR/build"
    # Integration tests need an S3 server; perf tests are benchmarks. A failed test runs
    # once more: UI tests with timeouts can miss one on a loaded machine (CI covers them).
    QT_QPA_PLATFORM=offscreen ctest --test-dir "$BUILD_DIR/build" --output-on-failure \
        -j"$(nproc)" -LE 'integration|perf' --repeat until-pass:2

    stage="$BUILD_DIR/stage"
    rm -rf "$stage"
    DESTDIR="$stage" cmake --install "$BUILD_DIR/build" --strip
    install -Dm644 "$root/LICENSE" "$stage/usr/share/licenses/s3-file-manager/LICENSE"
    if readelf -d "$stage/usr/bin/s3fm" | grep -q 'NEEDED.*libaws'; then
        echo "s3fm still links a shared AWS library" >&2
        exit 1
    fi

    mkdir -p "$out"
    archive="$out/s3-file-manager-$version-arch-x86_64.tar.zst"
    tar --zstd --sort=name --owner=0 --group=0 --numeric-owner -cf "$archive" -C "$stage" usr
    echo "$archive"
    ;;
*)
    sed -n '2,12p' "$0"
    exit 1
    ;;
esac
