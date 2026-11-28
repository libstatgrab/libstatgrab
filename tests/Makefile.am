# Makefile for libstatgrab/docs
# https://libstatgrab.org/

SUBDIRS = testlib $(tests_dirs) unity

EXTRA_DIST = tests.am

tests_dirs = single_threaded $(threaded_tests_dirs)
if ENABLE_THREADS
threaded_tests_dirs = multi_threaded
endif

if TEST_SCRIPTS
test: all
	$(PERL5) -MApp::Prove -e 'my $$app = App::Prove->new(); $$app->process_args(@ARGV); exit( $$app->run ? 0 : 1 );' $(tests_dirs)
endif
