/*
 * libstatgrab
 * https://libstatgrab.org/
 *
 * The *_diff() getters across changing item counts and failing refreshes,
 * through the public API.  fopen() is wrapped (-Wl,--wrap=fopen): the
 * statistics files are served from memory or fail with EMFILE.  The
 * scenarios follow GHSA-p29q-x496-4gjf and GHSA-89gf-hjq6-43hf.
 *
 * Linux only, as it fakes /proc/net/dev, /proc/diskstats and /proc/stat; exits 77
 * (skipped) elsewhere.
 */

#ifdef HAVE_CONFIG_H
#include "config.h"
#endif

#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <statgrab.h>

#include "test_timeout.h"

/*
 * Every fopen() of the link goes through the wrapper -- with illumos'
 * and Solaris' ld also those of system libraries such as libdevinfo -- so
 * it must exist on every platform, even where the test is skipped.
 */
FILE *__real_fopen(const char *path, const char *mode);
FILE *__wrap_fopen(const char *path, const char *mode);

#if defined(LINUX)

#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>

enum fake_mode { FAKE_OFF, FAKE_SERVE, FAKE_FAIL };

static enum fake_mode fake = FAKE_OFF;
static const char *fake_path;
static char fake_data[8192];

FILE *
__wrap_fopen(const char *path, const char *mode) {
	if( FAKE_OFF == fake || 0 != strcmp(path, fake_path) )
		return __real_fopen(path, mode);
	if( FAKE_FAIL == fake ) {
		errno = EMFILE;
		return NULL;
	}
	return fmemopen(fake_data, strlen(fake_data), mode);
}

/* a component under test: what to fake and how to read it back */
struct component {
	const char *name;
	const char *path;
	int multi; /* several items (MULTI_COMP_DIFF) or one (EASY_COMP_DIFF) */
	void (*serve)(size_t items, unsigned long long bump);
	/* a refresh that fails after storing part of its data, or NULL */
	void (*serve_broken)(unsigned long long bump);
	void *(*diff)(size_t *entries);
	unsigned long long (*value)(const void *stats, size_t i);
	unsigned long long unit; /* one step of a served counter */
};

/* served counter of item i: (1000 + i + bump) units */
static unsigned long long
total(const struct component *c, size_t i, unsigned long long bump) {
	return (1000 + i + bump) * c->unit;
}

static void
serve_net(size_t items, unsigned long long bump) {
	size_t i, off;

	off = (size_t)snprintf(fake_data, sizeof(fake_data),
		"Inter-|   Receive                                                |  Transmit\n"
		" face |bytes    packets errs drop fifo frame compressed multicast|bytes    packets errs drop fifo colls carrier compressed\n");
	for( i = 0; i < items; ++i )
		off += (size_t)snprintf(fake_data + off, sizeof(fake_data) - off,
			"if%u: %llu 10 0 0 0 0 0 0 %llu 10 0 0 0 0 0 0\n",
			(unsigned)i, 1000 + i + bump, 2000 + i + bump);
	fake = FAKE_SERVE;
}

static void
serve_disk(size_t items, unsigned long long bump) {
	size_t i, off = 0;

	fake_data[0] = '\0';
	for( i = 0; i < items; ++i )
		off += (size_t)snprintf(fake_data + off, sizeof(fake_data) - off,
			"   8 %4u disk%u 10 0 %llu 0 10 0 %llu 0 0 0 0\n",
			(unsigned)(i * 16), (unsigned)i, 1000 + i + bump, 2000 + i + bump);
	if( 0 == off ) /* fmemopen() rejects an empty buffer, a blank line is skipped */
		strcpy(fake_data, "\n");
	fake = FAKE_SERVE;
}

/* only the first line counts, items is always 1 */
static void
serve_cpu(size_t items, unsigned long long bump) {
	(void)items;
	snprintf(fake_data, sizeof(fake_data), "cpu  %llu 0 0 0 0\nintr 0\n", 1000 + bump);
	fake = FAKE_SERVE;
}

/* the cpu line is stored before the intr line fails to parse */
static void
serve_cpu_broken(unsigned long long bump) {
	snprintf(fake_data, sizeof(fake_data), "cpu  %llu 0 0 0 0\nintr x\n", 1000 + bump);
	fake = FAKE_SERVE;
}

static void *
diff_net(size_t *entries) {
	return sg_get_network_io_stats_diff(entries);
}

static void *
diff_disk(size_t *entries) {
	return sg_get_disk_io_stats_diff(entries);
}

static void *
diff_cpu(size_t *entries) {
	return sg_get_cpu_stats_diff(entries);
}

static unsigned long long
value_cpu(const void *stats, size_t i) {
	return ((const sg_cpu_stats *)stats)[i].user;
}

static unsigned long long
value_net(const void *stats, size_t i) {
	return ((const sg_network_io_stats *)stats)[i].rx;
}

static unsigned long long
value_disk(const void *stats, size_t i) {
	return ((const sg_disk_io_stats *)stats)[i].read_bytes;
}

static const struct component components[] = {
	{ "network_io", "/proc/net/dev", 1, serve_net, NULL, diff_net, value_net, 1 },
	/* disk counters are 512 byte sectors */
	{ "disk_io", "/proc/diskstats", 1, serve_disk, NULL, diff_disk, value_disk, 512 },
	{ "cpu", "/proc/stat", 0, serve_cpu, serve_cpu_broken, diff_cpu, value_cpu, 1 },
};

static int failures;

enum want_kind { WANT_FAILURE, WANT_TOTALS, WANT_DELTA };

/*
 * one diff call: WANT_FAILURE expects NULL with an error, WANT_TOTALS
 * the served counters of bump, WANT_DELTA a difference of one step for
 * each of want_entries items
 */
static void
check(const struct component *c, const char *step, enum want_kind want,
      size_t want_entries, unsigned long long bump) {
	size_t entries = 99, i;
	void *stats;
	sg_error err;
	int bad;

	/* logged before the call: shows which step hit the time limit */
	printf("# %s %s\n", c->name, step);
	stats = c->diff(&entries);
	err = sg_get_error();

	if( WANT_FAILURE == want )
		bad = NULL != stats || 0 != entries || SG_ERROR_NONE == err;
	else {
		bad = entries != want_entries || SG_ERROR_NONE != err ||
		      ( entries > 0 && NULL == stats );
		for( i = 0; !bad && i < entries; ++i )
			bad = c->value(stats, i) != ( WANT_TOTALS == want ? total(c, i, bump) : c->unit );
	}

	printf("%s %s %s: %s, %u entries, %s, first value %llu\n",
	       bad ? "not ok" : "ok", c->name, step, stats ? "data" : "NULL",
	       (unsigned)entries, sg_str_error(err),
	       stats && entries ? c->value(stats, 0) : 0ULL);
	failures += bad;
}

/* 15 -> 0 -> 1 -> 1 items, all refreshes successful */
static void
scenario_count_changes(const struct component *c) {
	if( !c->multi )
		return;
	c->serve(15, 0); check(c, "15 items, first call", WANT_TOTALS, 15, 0);
	c->serve(15, 1); check(c, "15 items", WANT_DELTA, 15, 0);
	c->serve(0, 0);  check(c, "0 items", WANT_DELTA, 0, 0);
	c->serve(1, 0);  check(c, "1 item, new", WANT_TOTALS, 1, 0);
	c->serve(1, 1);  check(c, "1 item", WANT_DELTA, 1, 0);
}

/*
 * a failed refresh is reported as an error and keeps the previous sample,
 * so the next call returns the delta over both intervals
 */
static void
scenario_failed_refresh(const struct component *c) {
	size_t n = c->multi ? 15 : 1;

	c->serve(n, 0);   check(c, "first call", WANT_TOTALS, n, 0);
	c->serve(n, 1);   check(c, "before failure", WANT_DELTA, n, 0);
	fake = FAKE_FAIL; check(c, "refresh fails", WANT_FAILURE, 0, 0);
	c->serve(n, 2);   check(c, "after failure", WANT_DELTA, n, 0);
}

/* a refresh failing halfway must not leave half a sample to diff against */
static void
scenario_partial_refresh(const struct component *c) {
	if( NULL == c->serve_broken )
		return;
	c->serve(1, 0);      check(c, "first call", WANT_TOTALS, 1, 0);
	c->serve(1, 1);      check(c, "before failure", WANT_DELTA, 1, 0);
	c->serve_broken(5);  check(c, "refresh fails halfway", WANT_FAILURE, 0, 0);
	c->serve(1, 2);      check(c, "after failure", WANT_DELTA, 1, 0);
}

/* GHSA-p29q-x496-4gjf: the first diff fails, the next finds one item */
static void
scenario_first_refresh_fails(const struct component *c) {
	if( !c->multi )
		return;
	fake = FAKE_FAIL; check(c, "first call fails", WANT_FAILURE, 0, 0);
	c->serve(1, 0);   check(c, "1 item", WANT_TOTALS, 1, 0);
	c->serve(1, 1);   check(c, "1 item again", WANT_DELTA, 1, 0);
}

int
main(void) {
	void (*const scenarios[])(const struct component *) = {
		scenario_count_changes, scenario_failed_refresh, scenario_partial_refresh,
		scenario_first_refresh_fails
	};
	size_t s, i;
	int status, failed = 0;
	pid_t pid;

	sg_test_timeout();
	for( s = 0; s < sizeof(scenarios) / sizeof(scenarios[0]); ++s ) {
		for( i = 0; i < sizeof(components) / sizeof(components[0]); ++i ) {
			/*
			 * a fresh process for every scenario: the previous
			 * sample lives in thread local storage, which
			 * sg_shutdown() doesn't release
			 */
			if( -1 == ( pid = fork() ) )
				return 99;
			if( 0 == pid ) {
				sg_test_timeout();
				if( SG_ERROR_NONE != sg_init(0) )
					_exit(99);
				fake_path = components[i].path;
				scenarios[s](&components[i]);
				fake = FAKE_OFF;
				sg_shutdown();
				_exit(failures ? 1 : 0);
			}
			if( pid != waitpid(pid, &status, 0) ) {
				printf("# %s: lost the child process\n", components[i].name);
				failed = 1;
			}
			else if( WIFSIGNALED(status) ) {
				printf("# %s: child killed by signal %d\n", components[i].name, WTERMSIG(status));
				failed = 1;
			}
			else if( !WIFEXITED(status) || 0 != WEXITSTATUS(status) )
				failed = 1;
		}
	}

	return failed;
}

#else

FILE *
__wrap_fopen(const char *path, const char *mode) {
	return __real_fopen(path, mode);
}

int
main(void) {
	sg_test_timeout();
	return 77;
}

#endif
