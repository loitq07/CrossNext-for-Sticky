#!/bin/sh
set -e
cd "$(dirname "$0")"
BUILD_DIR="${TMPDIR:-/tmp}/$(basename "${CXX:-c++}")-profiles-tests-$(cd ../.. && pwd | cksum | cut -d" " -f1)"
mkdir -p "$BUILD_DIR"

"${CXX:-c++}" -std=c++20 -O1 -Wall -Wextra -Werror \
  -I../../lib/hal -I../../src \
  test_profiles.cpp ../../src/apps_local/profiles/ProfileCore.cpp \
  -o "$BUILD_DIR/test_profiles"
"$BUILD_DIR/test_profiles"
