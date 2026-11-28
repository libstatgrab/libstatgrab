/*
 * libstatgrab
 * https://libstatgrab.org/
 *
 * Time limit for the test programs run by "make check": a test that runs
 * away (e.g. loops over freed memory) gets SIGALRM, reports the timeout
 * with a backtrace where backtrace() exists and fails.  The limit defaults
 * to SG_TEST_TIMEOUT_DEFAULT seconds and can be changed with the
 * environment variable SG_TEST_TIMEOUT (0 disables it), e.g. for emulated
 * targets.  stdout becomes line buffered, so the last step logged before a
 * timeout isn't lost.
 *
 * alarm() isn't inherited by fork(): call sg_test_timeout() in each child.
 */

#ifndef STATGRAB_TEST_TIMEOUT_H
#define STATGRAB_TEST_TIMEOUT_H

#ifdef HAVE_CONFIG_H
#include "config.h"
#endif

#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#ifdef HAVE_UNISTD_H
#include <unistd.h>
#endif
#if defined(HAVE_EXECINFO_H) && defined(HAVE_BACKTRACE)
#include <execinfo.h>
#endif

#define SG_TEST_TIMEOUT_DEFAULT 120

#ifdef HAVE_ALARM
static void
sg_test_timeout_handler(int sig) {
	static const char msg[] = "\n*** test timed out\n";
#if defined(HAVE_EXECINFO_H) && defined(HAVE_BACKTRACE)
	void *frames[64];
	int n = backtrace(frames, sizeof(frames) / sizeof(frames[0]));
#endif

	(void)sig;
	(void)!write(STDERR_FILENO, msg, sizeof(msg) - 1);
#if defined(HAVE_EXECINFO_H) && defined(HAVE_BACKTRACE)
	backtrace_symbols_fd(frames, n, STDERR_FILENO);
#endif
	_exit(1);
}
#endif

static void
sg_test_timeout(void) {
#ifdef HAVE_ALARM
	static int prepared = 0;
	const char *s = getenv("SG_TEST_TIMEOUT");

	if( !prepared ) {
		/* before any output: setvbuf() must come first on a stream */
		setvbuf(stdout, NULL, _IOLBF, BUFSIZ);
#if defined(HAVE_EXECINFO_H) && defined(HAVE_BACKTRACE)
		{
			/* backtrace() loads its unwinder on first use; not in the handler */
			void *frame;
			backtrace(&frame, 1);
		}
#endif
		signal(SIGALRM, sg_test_timeout_handler);
		prepared = 1;
	}
	alarm(s ? (unsigned)strtoul(s, NULL, 10) : SG_TEST_TIMEOUT_DEFAULT);
#endif
}

#endif /* ?STATGRAB_TEST_TIMEOUT_H */
