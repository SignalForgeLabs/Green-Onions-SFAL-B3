#!/usr/bin/env bash
set -euo pipefail

REPO_ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
SVG_NAME="Green Onions.svg"
SLUG="green_onions"

if [ -d "${REPO_ROOT}/assets" ]; then
    ASSETS_DIR="${REPO_ROOT}/assets"
elif [ -d "${REPO_ROOT}/Assets" ]; then
    ASSETS_DIR="${REPO_ROOT}/Assets"
else
    echo "Error: Neither assets/ nor Assets/ directory found in ${REPO_ROOT}" >&2
    exit 1
fi

SRC_SVG="${ASSETS_DIR}/${SVG_NAME}"
if [ ! -f "${SRC_SVG}" ]; then
    echo "Error: Source SVG not found: ${SRC_SVG}" >&2
    exit 1
fi

OUT_ROOT="${ASSETS_DIR}/icons/exported"
PNG_DIR="${OUT_ROOT}/png"
ICO_DIR="${OUT_ROOT}/ico"
mkdir -p "${PNG_DIR}" "${ICO_DIR}"

export_png() {
    local size="$1"
    local dest="$2"
    if command -v inkscape >/dev/null 2>&1; then
        inkscape "${SRC_SVG}" \
            --export-type=png \
            --export-width="${size}" \
            --export-height="${size}" \
            --export-filename="${dest}" >/dev/null 2>&1
    elif command -v rsvg-convert >/dev/null 2>&1; then
        rsvg-convert -w "${size}" -h "${size}" "${SRC_SVG}" -o "${dest}"
    else
        echo "Error: Neither inkscape nor rsvg-convert is installed." >&2
        exit 1
    fi
}

echo "Exporting PNG icons from \"${SRC_SVG}\"..."
export_png 1024 "${PNG_DIR}/${SLUG}_1024.png"
export_png 512  "${PNG_DIR}/${SLUG}_512.png"
export_png 128  "${PNG_DIR}/${SLUG}_128.png"

echo "Bundling multi-resolution Windows ICO -> ${ICO_DIR}/${SLUG}.ico..."
if command -v magick >/dev/null 2>&1; then
    magick "${PNG_DIR}/${SLUG}_1024.png" -background none -define icon:auto-resize=256,128,64,48,32,16 "${ICO_DIR}/${SLUG}.ico"
elif command -v convert >/dev/null 2>&1; then
    convert "${PNG_DIR}/${SLUG}_1024.png" -background none -define icon:auto-resize=256,128,64,48,32,16 "${ICO_DIR}/${SLUG}.ico"
else
    echo "Error: Neither magick nor convert (ImageMagick) is installed." >&2
    exit 1
fi

ls -lh "${PNG_DIR}/${SLUG}_1024.png" "${PNG_DIR}/${SLUG}_512.png" "${PNG_DIR}/${SLUG}_128.png" "${ICO_DIR}/${SLUG}.ico"
echo "Icon export complete."
