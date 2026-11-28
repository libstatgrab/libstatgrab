# Makefile for libstatgrab/examples
# https://libstatgrab.org/

noinst_LIBRARIES = libtestlib.a

EXTRA_DIST = mix_tests.pm run_tests.pm mk_run_tests.pl run_tests.t.in testlib.h test_timeout.h

# BUILT_HEADERS = helpers.h
libtestlib_a_SOURCES = err.c opt.c routines.c

AM_CPPFLAGS = -I$(top_srcdir) -I$(top_builddir)\
	      -I$(top_srcdir)/src -I$(top_builddir)/src\
	      -I$(top_srcdir)/src/libstatgrab -I$(top_builddir)/src/libstatgrab \
	       @CLIBFLAGS@
