# Makefile for libstatgrab/tests/cmocka
# https://libstatgrab.org/
#
# Interaction based unit tests of libstatgrab's internal APIs with cmocka:
# mocks behind the function pointers of the APIs under test, no linker
# tricks, so they run wherever cmocka is available.

include $(top_srcdir)/tests/tests.am

AM_CPPFLAGS += $(INC_CMOCKA)

LDADD = $(libstatgrab_check) $(LIBS_CMOCKA) $(test_libs)

cmocka_tests = test_vector_calls

check_PROGRAMS = $(cmocka_tests)
TESTS = $(cmocka_tests)

test_vector_calls_SOURCES = test_vector_calls.c
