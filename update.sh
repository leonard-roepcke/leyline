#!/usr/bin/env bash
set -euo pipefail

repo="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
build="$repo/build/release"
bin_dir="${HOME}/.local/bin"

cd "$repo"

if [ -n "$(git status --porcelain --untracked-files=no)" ]; then
    echo "Local changes found; skipping git pull." >&2
else
    git pull --ff-only
fi

cmake -S "$repo" -B "$build" -G Ninja -DCMAKE_BUILD_TYPE=Release >/dev/null
cmake --build "$build" --parallel
"$build/leyline_tests" --minimal

mkdir -p "$bin_dir"
ln -sf "$build/leyline" "$bin_dir/leyline"

echo "Leyline is up to date. Start it with: leyline"
