#!/usr/bin/env bash
# Fails if the repository tracks anything that must never be published here:
# executables, DLLs, game data, disc images, archives, patches of the game, dgVoodoo files, backups, logs,
# or any file that is not plain text.
# Usage: scripts/check-no-binaries.sh        (run from anywhere inside the repository)
set -euo pipefail
cd "$(git rev-parse --show-toplevel)"

bad=0
deny_ext='exe|dll|sys|ocx|so|dylib|o|obj|a|lib|zip|7z|rar|gz|tgz|bz2|xz|cab|msi|iso|nrg|bin|cue|img|mdf|mds|bak|log|avi|mov|mp4|mpg|mpeg|wav|mp3|ogg|bmp|tga|pcx|bfp|dat|sav|original'
deny_name='^(patchefg|patchsi[^/]*|setup|tourcars|uninstal|ddraw|d3dimm|dgvoodoo[^/]*|mss32|dsetup)\.(exe|dll|conf|ini)$'

while IFS= read -r -d '' f; do
  base="$(basename "$f")"
  lower="$(printf '%s' "$base" | tr '[:upper:]' '[:lower:]')"
  ext="${lower##*.}"
  if [[ "$lower" == *.* && "$ext" =~ ^($deny_ext)$ ]]; then
    echo "FORBIDDEN extension: $f"; bad=1; continue
  fi
  if [[ "$lower" =~ $deny_name ]]; then
    echo "FORBIDDEN file name: $f"; bad=1; continue
  fi
  # Anything that is not plain text (contains NUL bytes) is rejected. Empty files are fine.
  if [[ -s "$f" ]] && ! grep -Iq . "$f"; then
    echo "BINARY content: $f"; bad=1
  fi
done < <(git ls-files -z)

if (( bad )); then
  echo "error: forbidden files are tracked (see above). Only own source code and documentation may be committed." >&2
  exit 1
fi
echo "OK: no forbidden or binary files are tracked ($(git ls-files | wc -l) files checked)."
