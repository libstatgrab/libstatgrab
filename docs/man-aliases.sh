#!/bin/sh
# Install or remove the alias pages of a man page.
# usage: man-aliases.sh install|uninstall <mandir> <page.N>...
#
# The names are taken from the NAME section of each page: every name but
# the page's own gets a ".so manN/page.N" stub.  Runs on the target system,
# so it sticks to Bourne shell; AWK should be a POSIX awk (configure's
# AC_PROG_AWK), Solaris' /usr/bin/awk lacks sub() and gsub().

# Backticks on purpose: Solaris' /bin/sh (up to 10) has no $(...).
# shellcheck disable=SC2006

set -e

AWK=${AWK:-awk}
action=$1
mandir=$2
shift 2

for page in "$@"; do
	base=`basename "$page"`
	sect=`echo "$base" | sed 's/.*\.//'`
	self=`echo "$base" | sed 's/\.[^.]*$//'`
	names=`$AWK '/^\.SH "?NAME"?$/ { getline; sub(/ *\\\\-.*/, ""); gsub(/,/, " "); print; exit }' "$page"`
	for name in $names; do
		test "$name" = "$self" && continue
		stub=$mandir/man$sect/$name.$sect
		case $action in
		install)
			echo ".so man$sect/$base" > "$stub"
			;;
		uninstall)
			rm -f "$stub"
			;;
		*)
			echo "$0: unknown action '$action'" >&2
			exit 1
			;;
		esac
	done
done
