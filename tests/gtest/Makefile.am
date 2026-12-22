# Makefile for libstatgrab/tests/gtest
# https://libstatgrab.org/
#
# Tests of libstatgrab's public API from a consumer's point of view with
# GoogleTest: linked against the shared library, using statgrab.h from C++.

include $(top_srcdir)/tests/tests.am

AM_CPPFLAGS += $(INC_GTEST)

LDADD = $(libstatgrab_shared) $(LIBS_GTEST) $(test_libs)

gtest_tests = test_public_api

check_PROGRAMS = $(gtest_tests)
TESTS = $(gtest_tests)

test_public_api_SOURCES = test_public_api.cpp
