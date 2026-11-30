#!/bin/sh
# Generate a man page from its AsciiDoc source.
# usage: adoc2man.sh <asciidoctor> <source.adoc> <target.N>
#
# Asciidoctor also writes ".so" stubs for every further name in the NAME
# section; they are dropped here, man-aliases.sh creates them on install.
# The date in the page header is the last commit touching the source.

# Backticks on purpose: Solaris' /bin/sh (up to 10) has no $(...).
# shellcheck disable=SC2006

set -e
(unset CDPATH) > /dev/null 2>&1 && unset CDPATH

asciidoctor=$1
src=$2
target=$3
# absolute, as asciidoctor -r looks up relative paths in Ruby's load path
here=`dirname "$0"`
here=`cd "$here" && pwd`
tmp=$target.tmp

rm -rf "$tmp"
mkdir "$tmp"

date=`git log --no-show-signature -1 --format=%ad --date=short -- "$src" 2>/dev/null || :`
if test -n "$date"; then
	"$asciidoctor" -r "$here/manpage-converter.rb" -b manpage -a docdate="$date" -D "$tmp" "$src"
else
	"$asciidoctor" -r "$here/manpage-converter.rb" -b manpage -D "$tmp" "$src"
fi

# Asciidoctor names the page after the first entry of the NAME section
page=$tmp/`basename "$target"`
if test ! -f "$page" || sed -n 1p "$page" | grep '^\.so ' > /dev/null; then
	echo "$0: $src: the first name in the NAME section must be `basename "$target" | sed 's/\.[^.]*$//'`" >&2
	rm -rf "$tmp"
	exit 1
fi

sed -f "$here/roff-compat.sed" "$page" > "$target"
rm -rf "$tmp"
