#!/usr/bin/env bash

# Load this file in the current shell before configuring/building:
#   . scripts/vcpkg-vars.sh

script_path="${BASH_SOURCE[0]:-$0}"

export PROJECT_ROOT="$(CDPATH= cd -- "$(dirname -- "$script_path")/.." && pwd)"
export TOOLS_ROOT="${TOOLS_ROOT:-$HOME/tools}"
export VCPKG_ROOT="${VCPKG_ROOT:-$TOOLS_ROOT/vcpkg}"
export LOCAL_TOOLS_ROOT="${LOCAL_TOOLS_ROOT:-$TOOLS_ROOT/local/usr}"

if [ -d "$LOCAL_TOOLS_ROOT/bin" ]; then
    export PATH="$LOCAL_TOOLS_ROOT/bin:$PATH"
fi

if [ -d "$LOCAL_TOOLS_ROOT/lib/x86_64-linux-gnu" ]; then
    export LD_LIBRARY_PATH="$LOCAL_TOOLS_ROOT/lib/x86_64-linux-gnu${LD_LIBRARY_PATH:+:$LD_LIBRARY_PATH}"
fi

if [ -d "$VCPKG_ROOT" ]; then
    export PATH="$VCPKG_ROOT:$PATH"
    export CMAKE_TOOLCHAIN_FILE="${CMAKE_TOOLCHAIN_FILE:-$VCPKG_ROOT/scripts/buildsystems/vcpkg.cmake}"
else
    echo "Warning: VCPKG_ROOT does not exist: $VCPKG_ROOT" >&2
    echo "Install vcpkg there, or set VCPKG_ROOT before loading this script." >&2
fi

echo "C++ project environment loaded:"
echo "  VCPKG_ROOT=$VCPKG_ROOT"
echo "  CMAKE_TOOLCHAIN_FILE=${CMAKE_TOOLCHAIN_FILE:-not set}"
echo "  local tools=$LOCAL_TOOLS_ROOT/bin"
