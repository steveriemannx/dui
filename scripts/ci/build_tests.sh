#!/bin/sh
# Usage: sh scripts/ci/build_tests.sh PRESET [extra cmake --build arguments]
set -eu

preset=$1
shift
build_dir="build-presets/$preset"

# Ninja and Make expose targets through help; Visual Studio emits project files.
targets="$(
    {
        cmake --build "$build_dir" --target help 2>/dev/null |
            grep -oE 'dui_[a-z0-9_]*tests' || true
        for project in "$build_dir"/tests/dui_*tests.vcxproj; do
            [ -f "$project" ] || continue
            name=${project##*/}
            echo "${name%.vcxproj}"
        done
    } | sort -u
)"
if [ -z "$targets" ]; then
    echo "::error::no test executable found in $build_dir" >&2
    exit 1
fi

while IFS= read -r target; do
    set -- "$@" "$target"
done <<EOF
$targets
EOF
cmake --build --preset "$preset" "$@"
