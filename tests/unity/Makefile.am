# Makefile for libstatgrab/tests/unity
# https://libstatgrab.org/
#
# State based unit tests of libstatgrab's internal APIs with the bundled
# Unity framework (unity/, see unity/README.libstatgrab).

AUTOMAKE_OPTIONS = subdir-objects

include $(top_srcdir)/tests/tests.am

AM_CPPFLAGS += -I$(srcdir)/unity

LDADD = libunity.a $(libstatgrab_check) $(test_libs)

check_LIBRARIES = libunity.a
libunity_a_SOURCES = unity/unity.c unity/unity.h unity/unity_internals.h

unity_tests = test_vector

check_PROGRAMS = $(unity_tests)
TESTS = $(unity_tests)

test_vector_SOURCES = test_vector.c

EXTRA_DIST = unity/LICENSE.txt unity/README.libstatgrab
