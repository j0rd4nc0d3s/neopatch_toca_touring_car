#!/usr/bin/env bash
# Prints the CHANGELOG.md section (English + Spanish) of one version, for the release notes.
# Usage: scripts/extract-changelog.sh <version>      e.g. 1.0.0 or v1.0.0
# Exits with an error (and prints nothing) if the version has no section or the section is empty.
set -euo pipefail

version="${1:?usage: $0 <version>   e.g. 1.0.0 or v1.0.0}"
version="${version#v}"
if [[ ! "$version" =~ ^[0-9]+\.[0-9]+\.[0-9]+$ ]]; then
  echo "error: '$version' is not a version like 1.0.0" >&2
  exit 2
fi

cd "$(dirname "$0")/.."

section="$(awk -v ver="$version" '
  /^## \[/ {
    if (found) exit
    if (index($0, "## [" ver "]") == 1) { found = 1; next }
  }
  /^\[[^]]+\]: / { if (found) exit }
  found { print }
' CHANGELOG.md)"

# Trim leading/trailing blank lines.
section="$(printf '%s\n' "$section" | sed -e '/./,$!d' | sed -e ':a' -e '/^\n*$/{$d;N;ba' -e '}')"

if [[ -z "${section//[[:space:]]/}" ]]; then
  echo "error: CHANGELOG.md has no (or an empty) section '## [$version]'" >&2
  exit 1
fi
printf '%s\n' "$section"
