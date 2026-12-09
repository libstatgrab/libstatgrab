/*
 * libstatgrab
 * https://libstatgrab.org/
 *
 * Contracts of the public API, checked the way a consumer uses it: through
 * the shared library and statgrab.h, here from C++.
 */

#include <gtest/gtest.h>

#include <statgrab.h>

#include "test_timeout.h"

namespace {

class LibstatgrabEnvironment : public ::testing::Environment {
public:
	void SetUp() override { ASSERT_EQ(SG_ERROR_NONE, sg_init(0)); }
	void TearDown() override { sg_shutdown(); }
};

/* a component's reentrant getter, type erased for the table below */
struct Getter {
	const char *name;
	void *(*get_r)(size_t *entries);
};

template <typename T, T *(*fn)(size_t *)>
void *erase(size_t *entries) { return fn(entries); }

const Getter getters[] = {
	{ "host_info", erase<sg_host_info, sg_get_host_info_r> },
	{ "cpu_stats", erase<sg_cpu_stats, sg_get_cpu_stats_r> },
	{ "mem_stats", erase<sg_mem_stats, sg_get_mem_stats_r> },
	{ "load_stats", erase<sg_load_stats, sg_get_load_stats_r> },
	{ "user_stats", erase<sg_user_stats, sg_get_user_stats_r> },
	{ "swap_stats", erase<sg_swap_stats, sg_get_swap_stats_r> },
	{ "fs_stats", erase<sg_fs_stats, sg_get_fs_stats_r> },
	{ "disk_io_stats", erase<sg_disk_io_stats, sg_get_disk_io_stats_r> },
	{ "network_io_stats", erase<sg_network_io_stats, sg_get_network_io_stats_r> },
	{ "network_iface_stats", erase<sg_network_iface_stats, sg_get_network_iface_stats_r> },
	{ "page_stats", erase<sg_page_stats, sg_get_page_stats_r> },
	{ "process_stats", erase<sg_process_stats, sg_get_process_stats_r> },
};

class ReentrantGetter : public ::testing::TestWithParam<Getter> {};

/*
 * _r getters hand the buffer to the caller: entries matches the buffer,
 * and the caller frees it.  sg_free_stats_buf() directly, as the
 * sg_free_*() macros end with a ';' and cannot be used in an expression.
 */
TEST_P(ReentrantGetter, EntriesMatchBufferAndCallerFrees) {
	size_t entries = 12345;
	void *stats = GetParam().get_r(&entries);

	if (stats == nullptr) {
		sg_error err = sg_get_error();
		EXPECT_EQ(0u, entries);
		if (err == SG_ERROR_UNSUPPORTED || err == SG_ERROR_PERMISSION || err == SG_ERROR_OPEN)
			GTEST_SKIP() << GetParam().name << ": " << sg_str_error(err);
		FAIL() << GetParam().name << " failed: " << sg_str_error(err);
	}
	EXPECT_EQ(entries, sg_get_nelements(stats));
	EXPECT_EQ(SG_ERROR_NONE, sg_free_stats_buf(stats));
}

INSTANTIATE_TEST_SUITE_P(Components, ReentrantGetter, ::testing::ValuesIn(getters),
	[](const ::testing::TestParamInfo<Getter> &info) { return std::string(info.param.name); });

/* a snapshot diffed against itself yields the same entries, all zero */
TEST(DiffBetween, SameSnapshotIsZero) {
	size_t entries = 0, diffs = 0;
	sg_network_io_stats *now = sg_get_network_io_stats_r(&entries);

	ASSERT_NE(nullptr, now) << sg_str_error(sg_get_error());
	sg_network_io_stats *diff = sg_get_network_io_stats_diff_between(now, now, &diffs);
	ASSERT_NE(nullptr, diff) << sg_str_error(sg_get_error());
	ASSERT_EQ(entries, diffs);
	for (size_t i = 0; i < diffs; ++i) {
		EXPECT_EQ(0u, diff[i].rx) << diff[i].interface_name;
		EXPECT_EQ(0u, diff[i].tx) << diff[i].interface_name;
	}
	EXPECT_EQ(SG_ERROR_NONE, sg_free_stats_buf(diff));
	EXPECT_EQ(SG_ERROR_NONE, sg_free_stats_buf(now));
}

/* without a previous snapshot, the diff is the totals */
TEST(DiffBetween, WithoutLastIsTotals) {
	size_t entries = 0, diffs = 0;
	sg_network_io_stats *now = sg_get_network_io_stats_r(&entries);

	ASSERT_NE(nullptr, now) << sg_str_error(sg_get_error());
	sg_network_io_stats *diff = sg_get_network_io_stats_diff_between(now, nullptr, &diffs);
	ASSERT_NE(nullptr, diff) << sg_str_error(sg_get_error());
	ASSERT_EQ(entries, diffs);
	for (size_t i = 0; i < diffs; ++i)
		EXPECT_EQ(now[i].rx, diff[i].rx) << diff[i].interface_name;
	EXPECT_EQ(SG_ERROR_NONE, sg_free_stats_buf(diff));
	EXPECT_EQ(SG_ERROR_NONE, sg_free_stats_buf(now));
}

} // namespace

int main(int argc, char **argv) {
	sg_test_timeout();
	::testing::InitGoogleTest(&argc, argv);
	::testing::AddGlobalTestEnvironment(new LibstatgrabEnvironment);
	return RUN_ALL_TESTS();
}
