#!/usr/bin/env bash
# Single source of truth for the clang-format version and which files it covers.
#
#   clang_format.sh fix                 format every tracked C/C++ file
#   clang_format.sh check [<base-ref>]  check files changed since <base-ref>, or all files
#
# Set CLANG_FORMAT to use a local binary instead of the pinned version.
set -euo pipefail

VERSION=18.1.8
read -ra clang_format <<< "${CLANG_FORMAT:-pipx run clang-format==$VERSION}"

mode=${1:?usage: clang_format.sh fix|check [base-ref]}
base=${2:-}
pathspec=('*.c' '*.cpp' '*.h' '*.hpp' ':(exclude)tools/autocoders/templates/*')

list_files() {
  if [ -n "$base" ]; then
    git diff --name-only --diff-filter=ACMR -z "$base" HEAD -- "${pathspec[@]}"
  else
    git ls-files -z -- "${pathspec[@]}"
  fi
}

case "$mode" in
  fix)   list_files | xargs -0 -r "${clang_format[@]}" -i ;;
  check) list_files | xargs -0 -r "${clang_format[@]}" --dry-run --Werror ;;
  *)     echo "unknown mode: $mode" >&2; exit 2 ;;
esac
