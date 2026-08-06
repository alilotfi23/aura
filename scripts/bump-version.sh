#!/usr/bin/env bash
# bump-version.sh <new-version>
#
# Rewrites the VERSION field in CMakeLists.txt's project() declaration.
# This is CMake's own version mechanism (PROJECT_VERSION etc.), not a
# separate version file - see version.h.in for how it then flows into a
# generated C++ header.
#
# Called by semantic-release's @semantic-release/exec "prepare" step (see
# .releaserc.json) with the next release version as $1, e.g. "1.2.0".
set -euo pipefail

if [ $# -ne 1 ]; then
    echo "Usage: $0 <new-version>" >&2
    exit 1
fi

NEW_VERSION="$1"
CMAKE_FILE="$(dirname "$0")/../CMakeLists.txt"

if ! grep -qE 'project\(careueyes_clone VERSION [0-9]+\.[0-9]+\.[0-9]+ LANGUAGES CXX\)' "$CMAKE_FILE"; then
    echo "Error: could not find the expected project(...) line in $CMAKE_FILE" >&2
    echo "(the sed pattern below may need updating if CMakeLists.txt's project() line changed)" >&2
    exit 1
fi

sed -i -E "s/project\(careueyes_clone VERSION [0-9]+\.[0-9]+\.[0-9]+ LANGUAGES CXX\)/project(careueyes_clone VERSION ${NEW_VERSION} LANGUAGES CXX)/" "$CMAKE_FILE"

echo "Bumped CMakeLists.txt to version ${NEW_VERSION}"
