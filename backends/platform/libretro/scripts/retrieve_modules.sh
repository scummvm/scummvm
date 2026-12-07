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
		sub(/\r$/, "")
		if ($0 == "# After the game specific modules follow the shared modules") {
			found = 1
			next
		}
		if (found && /^###/) {
			complete = 1
			exit
		}
		if (found)
			print
	}
	END {
		if (!found) exit 11
		if (!complete) exit 12
	}
' < "$1" > "$tmp"; then
	if ! mv -f "$tmp" "$2"; then
		echo "Cannot replace shared modules file: $2" >&2
		exit 1
	fi
else
	status=$?
	case "$status" in
		11) echo "Missing shared modules start anchor in $1: # After the game specific modules follow the shared modules" >&2 ;;
		12) echo "Missing shared modules end anchor in $1: line starting with ### after the start anchor" >&2 ;;
		*) echo "Failed to extract shared modules from $1 (awk exit status $status)" >&2 ;;
	esac
	exit 1
fi
