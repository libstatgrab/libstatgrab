/*
 * libstatgrab
 * https://libstatgrab.org/
 *
 * State based unit tests for the internal vector API (vector.c).
 */

#ifdef HAVE_CONFIG_H
#include "config.h"
#endif

#include <stdio.h>
#include <string.h>

#include "unity.h"

#include "tools.h"
#include "test_timeout.h"

/* a minimal item type: a key to pair items by and a counter to diff */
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

static sg_error
test_item_compute_diff(const void *src, void *dst) {
	((test_item *)dst)->value -= ((const test_item *)src)->value;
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

static const sg_vector_init_info test_item_info = {
	sizeof(test_item),
	test_item_init,
	test_item_copy,
	test_item_compute_diff,
	test_item_compare,
	test_item_destroy
};

/* vector of the items "if<first>" .. "if<first+count-1>", value = base + index */
static sg_vector *
make_items(size_t first, size_t count, unsigned long long base) {
	sg_vector *v = sg_vector_create(1, count, count, &test_item_info);
	test_item *items;
	size_t i;

	TEST_ASSERT_NOT_NULL(v);
	items = VECTOR_DATA(v);
	for( i = 0; i < count; ++i ) {
		snprintf(items[i].name, sizeof(items[i].name), "if%u", (unsigned)(first + i));
		items[i].value = base + first + i;
	}
	return v;
}

static const test_item *
find_item(const sg_vector *v, const char *name) {
	const test_item *items = VECTOR_DATA_CONST(v);
	size_t i;

	for( i = 0; i < v->used_count; ++i )
		if( 0 == strcmp(items[i].name, name) )
			return &items[i];
	return NULL;
}

static sg_vector *diff, *cur, *last;

void
setUp(void) {
	/* logged before the test runs: shows which one hit the time limit */
	printf("# %s\n", Unity.CurrentTestName);
	diff = cur = last = NULL;
}

void
tearDown(void) {
	sg_vector_free(diff);
	sg_vector_free(cur);
	sg_vector_free(last);
}

/* GHSA-p29q-x496-4gjf: alloc_count must record what was allocated */
static void
test_create_empty_records_no_items(void) {
	cur = sg_vector_create(0, 0, 0, &test_item_info);

	TEST_ASSERT_NOT_NULL(cur);
	TEST_ASSERT_EQUAL_size_t(0, cur->used_count);
	TEST_ASSERT_EQUAL_size_t(0, cur->alloc_count);
}

static void
test_resize_empty_to_one(void) {
	test_item *items;

	cur = sg_vector_create(0, 0, 0, &test_item_info);
	cur = sg_vector_resize(cur, 1);
	TEST_ASSERT_NOT_NULL(cur);
	TEST_ASSERT_EQUAL_size_t(1, cur->used_count);
	TEST_ASSERT_GREATER_OR_EQUAL_size_t(1, cur->alloc_count);
	items = VECTOR_DATA(cur);
	TEST_ASSERT_EQUAL_STRING("", items[0].name);
	TEST_ASSERT_EQUAL_UINT64(0, items[0].value);
}

static void
test_diff_pairs_by_key(void) {
	test_item *items;

	cur = make_items(0, 3, 100);
	last = make_items(0, 3, 10);
	/* reverse the current order: pairing must not depend on positions */
	items = VECTOR_DATA(cur);
	strcpy(items[0].name, "if2");
	strcpy(items[2].name, "if0");

	TEST_ASSERT_EQUAL_INT(SG_ERROR_NONE, sg_vector_compute_diff(&diff, cur, last));
	TEST_ASSERT_EQUAL_size_t(3, diff->used_count);
	TEST_ASSERT_EQUAL_UINT64(100 - 12, find_item(diff, "if2")->value);
	TEST_ASSERT_EQUAL_UINT64(101 - 11, find_item(diff, "if1")->value);
	TEST_ASSERT_EQUAL_UINT64(102 - 10, find_item(diff, "if0")->value);
}

static void
test_diff_without_last_returns_totals(void) {
	cur = make_items(0, 2, 100);

	TEST_ASSERT_EQUAL_INT(SG_ERROR_NONE, sg_vector_compute_diff(&diff, cur, NULL));
	TEST_ASSERT_EQUAL_size_t(2, diff->used_count);
	TEST_ASSERT_EQUAL_UINT64(100, find_item(diff, "if0")->value);
	TEST_ASSERT_EQUAL_UINT64(101, find_item(diff, "if1")->value);
}

/* items without a partner in last keep their totals, like a first call */
static void
test_diff_new_item_keeps_totals(void) {
	cur = make_items(0, 2, 100);
	last = make_items(0, 1, 10);

	TEST_ASSERT_EQUAL_INT(SG_ERROR_NONE, sg_vector_compute_diff(&diff, cur, last));
	TEST_ASSERT_EQUAL_size_t(2, diff->used_count);
	TEST_ASSERT_EQUAL_UINT64(100 - 10, find_item(diff, "if0")->value);
	TEST_ASSERT_EQUAL_UINT64(101, find_item(diff, "if1")->value);
}

/* items without a partner in cur are dropped */
static void
test_diff_lost_item_is_dropped(void) {
	cur = make_items(1, 1, 100);
	last = make_items(0, 2, 10);

	TEST_ASSERT_EQUAL_INT(SG_ERROR_NONE, sg_vector_compute_diff(&diff, cur, last));
	TEST_ASSERT_EQUAL_size_t(1, diff->used_count);
	TEST_ASSERT_NULL(find_item(diff, "if0"));
	TEST_ASSERT_EQUAL_UINT64(101 - 11, find_item(diff, "if1")->value);
}

/* #148: last spans more bitmap words than cur */
static void
test_diff_shrink_across_word_boundary(void) {
	cur = make_items(39, 2, 100);
	last = make_items(0, 41, 10);

	TEST_ASSERT_EQUAL_INT(SG_ERROR_NONE, sg_vector_compute_diff(&diff, cur, last));
	TEST_ASSERT_EQUAL_size_t(2, diff->used_count);
	TEST_ASSERT_EQUAL_UINT64(139 - 49, find_item(diff, "if39")->value);
	TEST_ASSERT_EQUAL_UINT64(140 - 50, find_item(diff, "if40")->value);
}

static void
test_diff_grow_across_word_boundary(void) {
	cur = make_items(0, 41, 100);
	last = make_items(39, 2, 10);

	TEST_ASSERT_EQUAL_INT(SG_ERROR_NONE, sg_vector_compute_diff(&diff, cur, last));
	TEST_ASSERT_EQUAL_size_t(41, diff->used_count);
	TEST_ASSERT_EQUAL_UINT64(100, find_item(diff, "if0")->value);
	TEST_ASSERT_EQUAL_UINT64(139 - 49, find_item(diff, "if39")->value);
	TEST_ASSERT_EQUAL_UINT64(140 - 50, find_item(diff, "if40")->value);
}

/* duplicate keys pair in order, k-th with k-th, each one diffed once */
static void
test_diff_duplicate_keys_pair_in_order(void) {
	test_item *items;

	cur = make_items(0, 2, 0);
	last = make_items(0, 2, 0);
	items = VECTOR_DATA(cur);
	strcpy(items[0].name, "dup"); items[0].value = 100;
	strcpy(items[1].name, "dup"); items[1].value = 200;
	items = VECTOR_DATA(last);
	strcpy(items[0].name, "dup"); items[0].value = 10;
	strcpy(items[1].name, "dup"); items[1].value = 20;

	TEST_ASSERT_EQUAL_INT(SG_ERROR_NONE, sg_vector_compute_diff(&diff, cur, last));
	TEST_ASSERT_EQUAL_size_t(2, diff->used_count);
	items = VECTOR_DATA(diff);
	TEST_ASSERT_EQUAL_UINT64(100 - 10, items[0].value);
	TEST_ASSERT_EQUAL_UINT64(200 - 20, items[1].value);
}

/* GHSA-89gf-hjq6-43hf: an empty cur frees the diff, it must not dangle */
static void
test_diff_empty_cur_frees_diff(void) {
	cur = make_items(0, 2, 100);
	last = make_items(0, 2, 10);
	TEST_ASSERT_EQUAL_INT(SG_ERROR_NONE, sg_vector_compute_diff(&diff, cur, last));
	TEST_ASSERT_NOT_NULL(diff);
	sg_vector_free(cur);

	cur = sg_vector_create(1, 1, 0, &test_item_info);
	TEST_ASSERT_EQUAL_INT(SG_ERROR_NONE, sg_vector_compute_diff(&diff, cur, last));
	TEST_ASSERT_NULL(diff);
}

static void
test_diff_without_cur_is_an_error(void) {
	last = make_items(0, 1, 10);
	diff = make_items(0, 1, 0);

	TEST_ASSERT_EQUAL_INT(SG_ERROR_INVALID_ARGUMENT, sg_vector_compute_diff(&diff, NULL, last));
	TEST_ASSERT_NULL(diff);
}

int
main(void) {
	int failures;

	sg_test_timeout();
	/* errors are kept in libstatgrab's thread local storage */
	if( SG_ERROR_NONE != sg_init(0) )
		return 99;

	UNITY_BEGIN();
	RUN_TEST(test_create_empty_records_no_items);
	RUN_TEST(test_resize_empty_to_one);
	RUN_TEST(test_diff_pairs_by_key);
	RUN_TEST(test_diff_without_last_returns_totals);
	RUN_TEST(test_diff_new_item_keeps_totals);
	RUN_TEST(test_diff_lost_item_is_dropped);
	RUN_TEST(test_diff_shrink_across_word_boundary);
	RUN_TEST(test_diff_grow_across_word_boundary);
	RUN_TEST(test_diff_duplicate_keys_pair_in_order);
	RUN_TEST(test_diff_empty_cur_frees_diff);
	RUN_TEST(test_diff_without_cur_is_an_error);
	failures = UNITY_END();

	sg_shutdown();
	return failures;
}
