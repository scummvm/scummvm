#!/bin/sh

# Creates gk3.dat, the engine data for the Gabriel Knight 3 engine,
# by packaging the files/ directory into a zip.
#
# Usage: create_gk3.sh [output file]

set -e

if ! command -v zip >/dev/null 2>&1; then
	echo "$0: 'zip' is required but was not found in PATH"
	exit 1
fi

OUT=${1:-$(pwd)/gk3.dat}
case "$OUT" in
	/*) ;;
	*) OUT=$(pwd)/$OUT ;;
esac

# Build from a temporary copy with fixed modification times and a sorted file list,
# so the output doesn't depend on the checkout's timestamps or on directory order.
TMP=$(mktemp -d)
trap 'rm -rf "$TMP"' EXIT
cp -R "$(dirname "$0")/files/." "$TMP"
find "$TMP" -exec touch -h -d "2000-01-01 00:00:00" {} +

cd "$TMP"
rm -f "$OUT"
find . -type f | LC_ALL=C sort | zip -X -D -9 "$OUT" -@
ls -l "$OUT"
