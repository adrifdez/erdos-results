#!/usr/bin/env bash
set -euo pipefail
here="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
if [ "$#" -lt 3 ]; then
  echo "usage: sweep.sh N T OUTDIR [extra sweep711 flags]" >&2
  exit 2
fi
n="$1"; t="$2"; out="$3"; shift 3
pieces="${PIECES:-240}"
threads="${THREADS:-8}"
bin="${BIN:-$here/build/sweep711}"
mkdir -p "$out"
seq 0 $((pieces - 1)) | xargs -P "$threads" -I{} "$here/piece.sh" "$bin" "$n" "$t" "$pieces" "$out" {} "$@"
