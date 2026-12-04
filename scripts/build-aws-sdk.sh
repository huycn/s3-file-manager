#!/usr/bin/env bash
# Build the AWS SDK for C++ (S3 only) as static libraries into a prefix, for the Linux
# packages that cannot rely on the distribution's SDK: the AppImage, and the Arch
# prebuilt package (Arch's SDK libraries have unversioned sonames, so an SDK update can
# break a binary built against an older one without notice).
#
#   scripts/build-aws-sdk.sh <prefix> [work dir]
#
# Needs git, cmake (>= 3.25), ninja, a C/C++ compiler and the development files of
# curl, OpenSSL and zlib. The SDK and its CRT libraries are linked statically; curl,
# OpenSSL (libcrypto, via USE_OPENSSL instead of the bundled aws-lc, which would clash
# with the libcrypto curl and Qt load) and zlib stay shared. Then configure s3fm with
# -DCMAKE_PREFIX_PATH=<prefix>.
set -euo pipefail

# 1.11.906 (Arch's at the time) bundles an s2n-tls that does not build with OpenSSL 4.
AWS_SDK_VERSION=1.11.944 # keep in step with packaging/flatpak

prefix=${1:?usage: $0 <prefix> [work dir]}
work=${2:-$(mktemp -d)}
src="$work/aws-sdk-cpp-$AWS_SDK_VERSION"

if [[ ! -d "$src" ]]; then
    git clone --quiet --depth 1 --branch "$AWS_SDK_VERSION" --recurse-submodules \
        --shallow-submodules https://github.com/aws/aws-sdk-cpp.git "$src"
fi

cmake -S "$src" -B "$work/build" -G Ninja \
    -DCMAKE_BUILD_TYPE=Release \
    -DCMAKE_INSTALL_PREFIX="$prefix" \
    -DCMAKE_INSTALL_LIBDIR=lib \
    -DCMAKE_POSITION_INDEPENDENT_CODE=ON \
    -DBUILD_ONLY=s3 \
    -DBUILD_SHARED_LIBS=OFF \
    -DUSE_OPENSSL=ON \
    -DENABLE_TESTING=OFF \
    -DAUTORUN_UNIT_TESTS=OFF \
    -DAWS_SDK_WARNINGS_ARE_ERRORS=OFF \
    -DCUSTOM_MEMORY_MANAGEMENT=OFF \
    -DENABLE_UNITY_BUILD=ON
cmake --build "$work/build"
cmake --install "$work/build"
echo "AWS SDK $AWS_SDK_VERSION installed in $prefix"
