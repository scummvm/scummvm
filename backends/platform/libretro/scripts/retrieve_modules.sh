#!/bin/bash

 # Copyright (C) 2022 Giovanni Cascione <ing.cascione@gmail.com>
 #
 # This program is free software: you can redistribute it and/or modify
 # it under the terms of the GNU General Public License as published by
 # the Free Software Foundation, either version 3 of the License, or
 # (at your option) any later version.
 #
 # This program is distributed in the hope that it will be useful,
 # but WITHOUT ANY WARRANTY; without even the implied warranty of
 # MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 # GNU General Public License for more details.
 #
 # You should have received a copy of the GNU General Public License
 # along with this program.  If not, see <http://www.gnu.org/licenses/>.

# This script is to extract shared modules definitions from ScummVM
# Makefile.common, in order to be in sync with modifications upstream

# $1 [REQ] ScummVM Makefile.common full path
# $2 [REQ] Generated shared modules file

if [ "$#" -ne 2 ]; then
	echo "Usage: $0 <ScummVM Makefile.common> <shared modules file>" >&2
	exit 1
fi

if [ ! -f "$1" ] || [ ! -r "$1" ]; then
	echo "Cannot read ScummVM Makefile.common: $1" >&2
	exit 1
fi

tmp=$(mktemp "$2.XXXXXX") || {
	echo "Cannot create temporary shared modules file for: $2" >&2
	exit 1
}
trap 'rm -f "$tmp"' EXIT

if awk '
	{
		line = $0
		sub(/\r$/, "", line)

		if (line == "# After the game specific modules follow the shared modules") {
			starts++
			if (inside || ends)
				bad_order = 1
			inside = 1
			next
		}

		if (line == "# The build rules follow - normally you should have no need to") {
			ends++
			if (!inside)
				bad_order = 1
			inside = 0
			next
		}

		if (inside) {
			print line
			next
		}

		if (line ~ /^[ \t]*((override|export|private)[ \t]+)*MODULES[ \t]*[:+?!]*=/ ||
		    line ~ /^[ \t]*(override[ \t]+)?undefine[ \t]+MODULES([ \t]|$)/) {
			if (line !~ /^[ \t]*MODULES[ \t]*:=[ \t]*test[ \t]+devtools[ \t]+base[ \t]+\$\(MODULES\)[ \t]*$/ &&
			    line !~ /^[ \t]*MODULES[ \t]*:=[ \t]*\$\(MODULES_ORIG\)[ \t]*$/)
				unexpected_modules = 1
		}
	}
	END {
		if (starts != 1) exit 11
		if (ends != 1 || bad_order) exit 12
		if (unexpected_modules) exit 13
	}
' < "$1" > "$tmp"; then
	if ! cmp -s "$tmp" "$2" && ! mv -f "$tmp" "$2"; then
		echo "Cannot replace shared modules file: $2" >&2
		exit 1
	fi
else
	status=$?
	case "$status" in
		11) echo "Missing or duplicate shared modules start anchor in $1" >&2 ;;
		12) echo "Missing, duplicate or out-of-order shared modules end anchor in $1" >&2 ;;
		13) echo "Unexpected MODULES assignment outside the shared modules block in $1" >&2 ;;
		*) echo "Failed to extract shared modules from $1 (awk exit status $status)" >&2 ;;
	esac
	exit 1
fi
