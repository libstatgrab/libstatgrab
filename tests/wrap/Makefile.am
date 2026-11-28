# Makefile for libstatgrab/tests/wrap
# https://libstatgrab.org/
#
# Tests of the public API against faked libc functions: the linker's --wrap
# redirects libstatgrab's calls (fopen) to the test, which serves the data
# or fails on demand.  Needs libstatgrab linked statically, so its calls go
# through the wrapper.

include $(top_srcdir)/tests/tests.am

AM_LDFLAGS += -Wl,--wrap=fopen
LDADD = $(libstatgrab_check) $(test_libs)

wrap_tests = test_diff_refresh

check_PROGRAMS = $(wrap_tests)
TESTS = $(wrap_tests)

test_diff_refresh_SOURCES = test_diff_refresh.c
