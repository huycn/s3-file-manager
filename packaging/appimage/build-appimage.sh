#!/usr/bin/env bash
# Build the AppImage: s3-file-manager-<version>-x86_64.AppImage.
# Runs as root in an ubuntu:22.04 container (.github/workflows/release.yml), so the
# AppImage needs glibc 2.35 or newer on the user's system:
#
#   packaging/appimage/build-appimage.sh deps
#   packaging/appimage/build-appimage.sh build <out dir> [version]
#
# Qt comes from the Qt online repositories (aqtinstall), QtKeychain is fetched and linked
# statically (it uses libsecret), the AWS SDK is built statically (scripts/build-aws-sdk.sh,
# cached in $AWS_SDK_PREFIX); linuxdeploy then bundles Qt and the remaining shared libraries.
set -euo pipefail

root=$(cd "$(dirname "$0")/../.." && pwd)
QT_VERSION=${QT_VERSION:-6.8.3}
QT_ROOT=${QT_ROOT:-/opt/qt}
AWS_SDK_PREFIX=${AWS_SDK_PREFIX:-/opt/aws-sdk-static}
BUILD_DIR=${BUILD_DIR:-/tmp/s3fm-appimage}
TOOLS_DIR=${TOOLS_DIR:-/opt/linuxdeploy}

case "${1:-}" in
deps)
    export DEBIAN_FRONTEND=noninteractive
    apt-get update
    apt-get install -y --no-install-recommends \
        build-essential g++-12 git ca-certificates curl file pkg-config python3-pip \
        libssl-dev libcurl4-openssl-dev zlib1g-dev libsecret-1-dev libqrencode-dev \
        libgl1-mesa-dev libegl1-mesa-dev libglib2.0-dev libdbus-1-dev libfontconfig1-dev \
        libfreetype6-dev libxkbcommon-dev libxkbcommon-x11-0 libwayland-dev \
        libxcb-cursor0 libxcb-icccm4 libxcb-image0 libxcb-keysyms1 libxcb-randr0 \
        libxcb-render-util0 libxcb-shape0 libxcb-xinerama0 libxcb-xkb1 libxcb-xfixes0 \
        libxcb-sync1 libxcb-shm0 libx11-xcb1
    # Ubuntu 22.04's CMake (3.22) is older than the project's minimum (3.25).
    pip3 install --no-cache-dir 'cmake>=3.25,<4' ninja aqtinstall
    if [[ ! -x "$QT_ROOT/$QT_VERSION/gcc_64/bin/qmake" ]]; then
        aqt install-qt -O "$QT_ROOT" linux desktop "$QT_VERSION" linux_gcc_64
    fi
    mkdir -p "$TOOLS_DIR"
    for tool in linuxdeploy/linuxdeploy/releases/download/continuous/linuxdeploy-x86_64.AppImage \
                linuxdeploy/linuxdeploy-plugin-qt/releases/download/continuous/linuxdeploy-plugin-qt-x86_64.AppImage \
                linuxdeploy/linuxdeploy-plugin-appimage/releases/download/continuous/linuxdeploy-plugin-appimage-x86_64.AppImage; do
        [[ -x "$TOOLS_DIR/${tool##*/}" ]] || curl -fsSL -o "$TOOLS_DIR/${tool##*/}" "https://github.com/$tool"
        chmod +x "$TOOLS_DIR/${tool##*/}"
    done
    ;;
build)
    out=${2:?usage: $0 build <out dir> [version]}
    version=${3:-$(sed -n 's/^ *VERSION \([0-9.]*\)$/\1/p' "$root/CMakeLists.txt" | head -1)}
    qt="$QT_ROOT/$QT_VERSION/gcc_64"
    export CC=gcc-12 CXX=g++-12
    export LDFLAGS="${LDFLAGS:-} -Wl,--as-needed"
    if [[ ! -f "$AWS_SDK_PREFIX/lib/cmake/AWSSDK/AWSSDKConfig.cmake" ]]; then
        "$root/scripts/build-aws-sdk.sh" "$AWS_SDK_PREFIX" "$BUILD_DIR/aws"
    fi
    # OpenGL_GL_PREFERENCE=LEGACY: Qt Gui's link interface would otherwise add libOpenGL.so.0
    # and libGLX.so.0 (GLVND), which AppImages leave to the host and some systems lack
    # (Debian: libopengl0). --as-needed keeps them too, because the bundled Qt uses GL but
    # names only libGL.so.1, which every desktop has; link that one instead.
    cmake -S "$root" -B "$BUILD_DIR/build" -G Ninja \
        -DCMAKE_BUILD_TYPE=Release \
        -DCMAKE_INSTALL_PREFIX=/usr \
        -DCMAKE_PREFIX_PATH="$qt;$AWS_SDK_PREFIX" \
        -DS3FM_FETCH_QTKEYCHAIN=ON \
        -DOpenGL_GL_PREFERENCE=LEGACY
    cmake --build "$BUILD_DIR/build"
    QT_QPA_PLATFORM=offscreen ctest --test-dir "$BUILD_DIR/build" --output-on-failure \
        -j"$(nproc)" -LE 'integration|perf' --repeat until-pass:2

    appdir="$BUILD_DIR/AppDir"
    rm -rf "$appdir"
    DESTDIR="$appdir" cmake --install "$BUILD_DIR/build" --strip
    # The linuxdeploy tools are AppImages themselves; no FUSE in containers.
    export APPIMAGE_EXTRACT_AND_RUN=1
    export QMAKE="$qt/bin/qmake" LD_LIBRARY_PATH="$qt/lib"
    # Qt Svg: our icons and the system icon themes are SVG (loaded through plugins, which
    # the plugin cannot see from the binary). Wayland next to the default xcb.
    export EXTRA_QT_MODULES="svg;waylandclient" EXTRA_QT_PLUGINS="svg;waylandclient"
    export EXTRA_PLATFORM_PLUGINS="libqwayland-generic.so;libqwayland-egl.so"
    export LDAI_OUTPUT="s3-file-manager-$version-x86_64.AppImage"
    mkdir -p "$out"
    cd "$out"
    "$TOOLS_DIR/linuxdeploy-x86_64.AppImage" --appdir "$appdir" \
        --desktop-file "$appdir/usr/share/applications/io.github.huycn.s3fm.desktop" \
        --icon-file "$appdir/usr/share/icons/hicolor/scalable/apps/io.github.huycn.s3fm.svg" \
        --plugin qt --output appimage
    echo "$out/$LDAI_OUTPUT"
    ;;
*)
    sed -n '2,12p' "$0"
    exit 1
    ;;
esac
