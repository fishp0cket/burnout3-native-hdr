#!/bin/bash
set -euo pipefail
dir=$(cd "$(dirname "$0")" && pwd)
tmp=$(mktemp -d)
trap 'rm -f "$tmp/check"; rmdir "$tmp"' EXIT
g++ -DB3_HDR_SHADERS=1 -std=c++20 -Iinclude -Itools/native -Isrc/native -fno-access-control "$dir/check.cpp" src/b3settings/{settings,page,menu}.cpp -o "$tmp/check"
"$tmp/check"
