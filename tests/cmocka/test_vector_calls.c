/*
 * libstatgrab
 * https://libstatgrab.org/
 *
 * Interaction based unit tests for the internal vector API (vector.c):
 * which callbacks sg_vector_compute_diff() calls, and with what.
 */

#ifdef HAVE_CONFIG_H
#include "config.h"
#endif

#include <stdarg.h>
#include <stddef.h>
#include <stdint.h>
#include <setjmp.h>
#include <stdio.h>
#include <string.h>

#include <cmocka.h>

#include "tools.h"
#include "test_timeout.h"

typedef struct {
	char name[16];
	unsigned long long value;
} test_item;

static void
test_item_init(void *item) {
	memset(item, 0, sizeof(test_item));
}

static sg_error
test_item_copy(const void *src, void *dst) {
	memcpy(dst, src, sizeof(test_item));
	return SG_ERROR_NONE;
}

/* mocked: every call is checked against the expected pairs */
static sg_error
mock_compute_diff(const void *src, void *dst) {
	const test_item *s = src;
	test_item *d = dst;

	check_expected_ptr(s->name);
	check_expected_ptr(d->name);
	check_expected(s->value);
	check_expected(d->value);
	return SG_ERROR_NONE;
}

static int
test_item_compare(const void *a, const void *b) {
	return strcmp(((const test_item *)a)->name, ((const test_item *)b)->name);
}

static void
test_item_destroy(void *item) {
	(void)item;
}

static const sg_vector_init_info mock_item_info = {
	sizeof(test_item),
	test_item_init,
	test_item_copy,
	mock_compute_diff,
	test_item_compare,
	test_item_destroy
};

/* items named by names, valued base, base + 1, ... */
static sg_vector *
make_items(const char *const *names, size_t count, unsigned long long base) {
	sg_vector *v = sg_vector_create(1, count, count, &mock_item_info);
	test_item *items;
	size_t i;

	assert_non_null(v);
	items = VECTOR_DATA(v);
	for( i = 0; i < count; ++i ) {
		snprintf(items[i].name, sizeof(items[i].name), "%s", names[i]);
		items[i].value = base + i;
	}
	return v;
}

/* compute_diff_fn(last item, diff item) is called once for each pair */
static void
expect_diff(const char *name, unsigned long long last_value, unsigned long long cur_value) {
	expect_string(mock_compute_diff, s->name, name);
	expect_string(mock_compute_diff, d->name, name);
	expect_value(mock_compute_diff, s->value, last_value);
	expect_value(mock_compute_diff, d->value, cur_value);
}

static void
test_diff_called_once_per_pair(void **state) {
	static const char *const names[] = { "eth0", "eth1", "lo" };
	sg_vector *cur = make_items(names, 3, 100), *last = make_items(names, 3, 10), *diff = NULL;

	(void)state;
	expect_diff("eth0", 10, 100);
	expect_diff("eth1", 11, 101);
	expect_diff("lo", 12, 102);
	assert_int_equal(SG_ERROR_NONE, sg_vector_compute_diff(&diff, cur, last));

	sg_vector_free(diff);
	sg_vector_free(cur);
	sg_vector_free(last);
}

static void
test_diff_not_called_for_unpaired(void **state) {
	static const char *const cur_names[] = { "eth0", "new0" };
	static const char *const last_names[] = { "gone0", "eth0" };
	sg_vector *cur = make_items(cur_names, 2, 100), *last = make_items(last_names, 2, 10), *diff = NULL;

	(void)state;
	expect_diff("eth0", 11, 100);
	assert_int_equal(SG_ERROR_NONE, sg_vector_compute_diff(&diff, cur, last));

	sg_vector_free(diff);
	sg_vector_free(cur);
	sg_vector_free(last);
}

static void
test_diff_not_called_without_last(void **state) {
	static const char *const names[] = { "eth0", "lo" };
	sg_vector *cur = make_items(names, 2, 100), *diff = NULL;

	(void)state;
	assert_int_equal(SG_ERROR_NONE, sg_vector_compute_diff(&diff, cur, NULL));
	assert_int_equal(2, diff->used_count);

	sg_vector_free(diff);
	sg_vector_free(cur);
}

/* duplicate keys: each item gets exactly one partner, k-th with k-th */
static void
test_diff_once_per_duplicate(void **state) {
	static const char *const names[] = { "dup", "dup" };
	sg_vector *cur = make_items(names, 2, 100), *last = make_items(names, 2, 10), *diff = NULL;

	(void)state;
	expect_diff("dup", 10, 100);
	expect_diff("dup", 11, 101);
	assert_int_equal(SG_ERROR_NONE, sg_vector_compute_diff(&diff, cur, last));

	sg_vector_free(diff);
	sg_vector_free(cur);
	sg_vector_free(last);
}

static int
setup(void **state) {
	(void)state;
	/* errors are kept in libstatgrab's thread local storage */
	return SG_ERROR_NONE == sg_init(0) ? 0 : -1;
}

static int
teardown(void **state) {
	(void)state;
	sg_shutdown();
	return 0;
}

int
main(void) {
	const struct CMUnitTest tests[] = {
		cmocka_unit_test(test_diff_called_once_per_pair),
		cmocka_unit_test(test_diff_not_called_for_unpaired),
		cmocka_unit_test(test_diff_not_called_without_last),
		cmocka_unit_test(test_diff_once_per_duplicate),
	};

	sg_test_timeout();
	return cmocka_run_group_tests(tests, setup, teardown);
}
