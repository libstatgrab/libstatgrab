/*
 * libstatgrab
 * https://libstatgrab.org/
 *
 * State based unit tests for internal helpers (tools.h).
 */

#ifdef HAVE_CONFIG_H
#include "config.h"
#endif

#include <string.h>

#include "unity.h"

#include "tools.h"
#include "test_timeout.h"

void setUp(void) {}
void tearDown(void) {}

/* the highest bit of a word and the first of the next one */
static void
test_bits_across_word_boundary(void) {
	unsigned v[3];
	size_t bit = 0;

	memset(v, 0, sizeof(v));
	BIT_SET(v, 31);
	BIT_SET(v, 32);
	BIT_SET(v, 8 * sizeof(v) - 1);

	TEST_ASSERT_FALSE(BIT_ISSET(v, 30));
	TEST_ASSERT_TRUE(BIT_ISSET(v, 31));
	TEST_ASSERT_TRUE(BIT_ISSET(v, 32));
	TEST_ASSERT_EQUAL_UINT(1, BIT_GET(v, 31));
	TEST_ASSERT_EQUAL_UINT(0, BIT_GET(v, 33));
	TEST_ASSERT_TRUE(BIT_ISSET(v, 8 * sizeof(v) - 1));

	BIT_SCAN_FWD(v, bit);
	TEST_ASSERT_EQUAL_size_t(31, bit);
}

int
main(void) {
	sg_test_timeout();
	UNITY_BEGIN();
	RUN_TEST(test_bits_across_word_boundary);
	return UNITY_END();
}
