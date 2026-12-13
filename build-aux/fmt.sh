#!/usr/bin/env bash

set -euo pipefail

check=0
help=0

for arg in "$@"; do
    case "$arg" in
        --help|-h)
            help=1
            ;;
        --check)
            check=1
            ;;
        *)
            echo "$(tput bold)$(tput setaf 1)error:$(tput sgr0)$(tput setaf 1) Unexpected option '$arg'$(tput sgr0)"
            exit 1
    esac
done

if [ $help -eq 1 ]; then
    echo "$(tput bold)Usage:$(tput sgr0) $0 [$(tput setaf 2)--help$(tput sgr0)] [$(tput setaf 2)--check$(tput sgr0)]"
    echo ""
    echo "$(tput bold)options:$(tput sgr0)"
    echo "  $(tput setaf 6)-h$(tput sgr0), $(tput setaf 2)--help$(tput sgr0)      show this help message and exit"
    echo "  $(tput setaf 2)--check$(tput sgr0)         only check that the formatting is correct and exit"
    exit
fi

meson_format_args=(--recursive)
clang_format_args=()
if [ $check -eq 1 ]; then
    clang_format_args+=(--Werror --dry-run)
    meson_format_args+=(--check-only)
else
    clang_format_args+=(-i)
    meson_format_args+=(--inplace)
fi

meson=(meson)
clang_format=(clang-format -style=file)

set -x
find libgnomemusic \( -name '*.c' -or -name '*.h' -or -name '*.cpp' \) -exec "${clang_format[@]}" "${clang_format_args[@]}" {} +
"${meson[@]}" format "${meson_format_args[@]}" libgnomemusic/meson.build

