#!/usr/bin/env bash
set -euo pipefail

repo="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
build="$repo/build/release"
bin_dir="${HOME}/.local/bin"

cd "$repo"

before="$(git rev-parse HEAD)"
if [ -n "$(git status --porcelain --untracked-files=no)" ]; then
    echo "Local changes found; skipping git pull." >&2
else
    git pull --ff-only --quiet
fi
after="$(git rev-parse HEAD)"

if [ "$before" = "$after" ]; then
    echo "No new version on GitHub. Current: $(git log -1 --format='%h %s')"
else
    echo "New in this update:"
    git log --format='  - %s' "$before..$after"
fi

echo "Building..."
cmake -S "$repo" -B "$build" -G Ninja -DCMAKE_BUILD_TYPE=Release >/dev/null
cmake --build "$build" --parallel >/dev/null
"$build/leyline_tests" --minimal

mkdir -p "$bin_dir"
ln -sf "$build/leyline" "$bin_dir/leyline"

echo "Done. Start the game with: leyline"
