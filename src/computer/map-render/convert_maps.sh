#!/usr/bin/env bash
# Convert saved Zigma Spark 980 maps (relo files from fetch_saved_maps.sh)
# into PNG and JPG images.
#
# Builds zigma_map_render.c with the Makefile next to this script (it reuses
# the robot's own decoder in src/robot/src/zigma_maps.c), renders each map to
# a full-size PPM, then converts it with ImageMagick.
#
# Usage: convert_maps.sh MAPS_DIR [-o OUTDIR] [-s SCALE]
#   MAPS_DIR  directory searched recursively for MAP_<id> and *.map files
#   -o OUTDIR output directory (default: MAPS_DIR/images)
#   -s SCALE  integer pixel upscale per grid cell, 1..16 (default: 4)

set -euo pipefail

usage() { sed -n '2,13p' "$0" | sed 's/^# \{0,1\}//'; exit "${1:-0}"; }

src_dir=$(cd "$(dirname "$0")" && pwd)
in="" out="" scale=4
while (($#)); do
    case "$1" in
        -o) out="$2"; shift 2 ;;
        -s) scale="$2"; shift 2 ;;
        -h|--help) usage 0 ;;
        -*) echo "Unknown option: $1" >&2; usage 2 ;;
        *) in="$1"; shift ;;
    esac
done
[[ -n $in && -d $in ]] || usage 2
out="${out:-$in/images}"

if command -v magick >/dev/null; then im=(magick)
elif command -v convert >/dev/null; then im=(convert)
else echo "ImageMagick (magick or convert) is required" >&2; exit 1; fi

mkdir -p "$out"
# Build (or refresh) the renderer with this directory's Makefile.
make -s -C "$src_dir" HOST_CC="${CC:-cc}"
bin="$src_dir/build/zigma-map-render"

tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT

ok=0 fail=0
while IFS= read -r -d '' f; do
    rel=${f#"$in"/}
    name=${rel//\//_}            # native/MAP_21 -> native_MAP_21
    name=${name%.map}
    ppm="$tmp/$name.ppm"
    if meta=$("$bin" "$f" "$ppm" "$scale"); then
        "${im[@]}" "$ppm" "$out/$name.png"
        "${im[@]}" "$ppm" -quality 92 "$out/$name.jpg"
        echo "$rel -> $name.{png,jpg}  ($meta)"
        ok=$((ok + 1))
    else
        echo "$rel: skipped" >&2
        fail=$((fail + 1))
    fi
done < <(find "$in" -path "$out" -prune -o -type f \( -name 'MAP_*' -o -name '*.map' \) -print0 | sort -z)

echo "Done: $ok converted, $fail failed, images in $out/"
((ok > 0))
