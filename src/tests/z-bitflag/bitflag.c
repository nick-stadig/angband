/* z-bitflag/bitflag.c - unit tests for z-bitflag */

#include "unit-test.h"
#include "z-bitflag.h"

NOSETUP
NOTEARDOWN

/* Use a small fixed-size flag array throughout tests */
#define SZ 2  /* 2 bytes = 16 flags */

/* Flags are 1-indexed; FLAG_START == 1 */
#define F1  1
#define F2  2
#define F8  8
#define F9  9
#define F16 16

static int test_flag_has(void *state)
{
	bitflag f[SZ];

	flag_wipe(f, SZ);
	require(!flag_has(f, SZ, F1));

	flag_on(f, SZ, F1);
	require(flag_has(f, SZ, F1));
	require(!flag_has(f, SZ, F2));

	/* FLAG_END should always return false */
	require(!flag_has(f, SZ, FLAG_END));

	ok;
}

static int test_flag_next(void *state)
{
	bitflag f[SZ];
	int nxt;

	flag_wipe(f, SZ);

	/* Empty set: flag_next from FLAG_START should return FLAG_END */
	nxt = flag_next(f, SZ, FLAG_START);
	eq(nxt, FLAG_END);

	/* Set flags F2 and F9, iterate and collect */
	flag_on(f, SZ, F2);
	flag_on(f, SZ, F9);

	nxt = flag_next(f, SZ, FLAG_START);
	eq(nxt, F2);
	nxt = flag_next(f, SZ, nxt + 1);
	eq(nxt, F9);
	nxt = flag_next(f, SZ, nxt + 1);
	eq(nxt, FLAG_END);

	ok;
}

static int test_flag_count(void *state)
{
	bitflag f[SZ];

	flag_wipe(f, SZ);
	eq(flag_count(f, SZ), 0);

	flag_on(f, SZ, F1);
	eq(flag_count(f, SZ), 1);

	flag_on(f, SZ, F8);
	flag_on(f, SZ, F9);
	eq(flag_count(f, SZ), 3);

	flag_setall(f, SZ);
	eq(flag_count(f, SZ), (int)(SZ * FLAG_WIDTH));

	ok;
}

static int test_flag_is_empty(void *state)
{
	bitflag f[SZ];

	flag_wipe(f, SZ);
	require(flag_is_empty(f, SZ));

	flag_on(f, SZ, F2);
	require(!flag_is_empty(f, SZ));

	flag_off(f, SZ, F2);
	require(flag_is_empty(f, SZ));

	ok;
}

static int test_flag_is_full(void *state)
{
	bitflag f[SZ];

	flag_setall(f, SZ);
	require(flag_is_full(f, SZ));

	flag_off(f, SZ, F1);
	require(!flag_is_full(f, SZ));

	ok;
}

static int test_flag_on_off(void *state)
{
	bitflag f[SZ];

	flag_wipe(f, SZ);

	/* Setting a flag that was off returns true (change made) */
	require(flag_on(f, SZ, F1));
	require(flag_has(f, SZ, F1));

	/* Setting a flag that is already on returns false (no change) */
	require(!flag_on(f, SZ, F1));

	/* Clearing a flag that was on returns true */
	require(flag_off(f, SZ, F1));
	require(!flag_has(f, SZ, F1));

	/* Clearing a flag that is already off returns false */
	require(!flag_off(f, SZ, F1));

	ok;
}

static int test_flag_wipe_setall(void *state)
{
	bitflag f[SZ];

	flag_setall(f, SZ);
	require(flag_is_full(f, SZ));

	flag_wipe(f, SZ);
	require(flag_is_empty(f, SZ));

	ok;
}

static int test_flag_negate(void *state)
{
	bitflag f[SZ];

	flag_wipe(f, SZ);
	flag_on(f, SZ, F1);
	flag_negate(f, SZ);

	require(!flag_has(f, SZ, F1));
	require(flag_has(f, SZ, F2));
	require(flag_has(f, SZ, F9));

	ok;
}

static int test_flag_copy(void *state)
{
	bitflag src[SZ], dst[SZ];

	flag_wipe(src, SZ);
	flag_on(src, SZ, F2);
	flag_on(src, SZ, F9);

	flag_wipe(dst, SZ);
	flag_copy(dst, src, SZ);

	require(flag_is_equal(dst, src, SZ));
	require(flag_has(dst, SZ, F2));
	require(flag_has(dst, SZ, F9));
	require(!flag_has(dst, SZ, F1));

	ok;
}

static int test_flag_union(void *state)
{
	bitflag a[SZ], b[SZ];

	flag_wipe(a, SZ);
	flag_wipe(b, SZ);
	flag_on(a, SZ, F1);
	flag_on(b, SZ, F2);

	/* Union adds b's flags to a; a changes so returns true */
	require(flag_union(a, b, SZ));
	require(flag_has(a, SZ, F1));
	require(flag_has(a, SZ, F2));

	/* Union of identical sets returns false */
	require(!flag_union(a, b, SZ));

	ok;
}

static int test_flag_inter(void *state)
{
	bitflag a[SZ], b[SZ];

	flag_wipe(a, SZ);
	flag_wipe(b, SZ);
	flag_on(a, SZ, F1);
	flag_on(a, SZ, F2);
	flag_on(b, SZ, F2);
	flag_on(b, SZ, F9);

	/* Intersection keeps only flags in both; a loses F1, gains nothing */
	require(flag_inter(a, b, SZ));
	require(!flag_has(a, SZ, F1));
	require(flag_has(a, SZ, F2));
	require(!flag_has(a, SZ, F9));

	/* When flags1 is already a subset of flags2, no bits change:
	 * delta must be false.  Regression test for the bug where delta was
	 * set using inequality (flags1 != flags2) instead of
	 * (flags1 & ~flags2), causing a false positive when flags2 has extra
	 * bits that flags1 does not. */
	flag_wipe(a, SZ);
	flag_wipe(b, SZ);
	flag_on(a, SZ, F9);     /* a = {F9} - only in byte 1 */
	flag_on(b, SZ, F2);     /* b = {F2, F9} - F2 in byte 0, F9 in byte 1 */
	flag_on(b, SZ, F9);
	/* a is a subset of b: intersection should not change a */
	require(!flag_inter(a, b, SZ));
	require(flag_has(a, SZ, F9));

	ok;
}

static int test_flag_diff(void *state)
{
	bitflag a[SZ], b[SZ];

	flag_wipe(a, SZ);
	flag_wipe(b, SZ);
	flag_on(a, SZ, F1);
	flag_on(a, SZ, F2);
	flag_on(b, SZ, F2);

	/* Diff removes b's flags from a */
	require(flag_diff(a, b, SZ));
	require(flag_has(a, SZ, F1));
	require(!flag_has(a, SZ, F2));

	/* Diff with no overlap returns false */
	require(!flag_diff(a, b, SZ));

	ok;
}

static int test_flag_is_inter(void *state)
{
	bitflag a[SZ], b[SZ];

	flag_wipe(a, SZ);
	flag_wipe(b, SZ);

	require(!flag_is_inter(a, b, SZ));

	flag_on(a, SZ, F1);
	flag_on(b, SZ, F2);
	require(!flag_is_inter(a, b, SZ));

	flag_on(b, SZ, F1);
	require(flag_is_inter(a, b, SZ));

	ok;
}

static int test_flag_is_subset(void *state)
{
	bitflag a[SZ], b[SZ];

	flag_wipe(a, SZ);
	flag_wipe(b, SZ);

	/* Empty is a subset of anything */
	require(flag_is_subset(a, b, SZ));

	flag_on(a, SZ, F1);
	flag_on(a, SZ, F2);
	flag_on(b, SZ, F1);

	/* b={F1} is a subset of a={F1,F2} */
	require(flag_is_subset(a, b, SZ));
	/* a={F1,F2} is not a subset of b={F1} */
	require(!flag_is_subset(b, a, SZ));

	ok;
}

static int test_flag_is_equal(void *state)
{
	bitflag a[SZ], b[SZ];

	flag_wipe(a, SZ);
	flag_wipe(b, SZ);
	require(flag_is_equal(a, b, SZ));

	flag_on(a, SZ, F1);
	require(!flag_is_equal(a, b, SZ));

	flag_on(b, SZ, F1);
	require(flag_is_equal(a, b, SZ));

	ok;
}

static int test_flags_test(void *state)
{
	bitflag f[SZ];

	flag_wipe(f, SZ);
	flag_on(f, SZ, F2);

	require(flags_test(f, SZ, F2, FLAG_END));
	require(!flags_test(f, SZ, F1, FLAG_END));
	require(flags_test(f, SZ, F1, F2, FLAG_END));

	ok;
}

static int test_flags_test_all(void *state)
{
	bitflag f[SZ];

	flag_wipe(f, SZ);
	flag_on(f, SZ, F1);
	flag_on(f, SZ, F2);

	require(flags_test_all(f, SZ, F1, F2, FLAG_END));
	require(!flags_test_all(f, SZ, F1, F9, FLAG_END));
	require(flags_test_all(f, SZ, F1, FLAG_END));

	ok;
}

static int test_flags_set_clear(void *state)
{
	bitflag f[SZ];

	flag_wipe(f, SZ);

	/* flags_set sets multiple flags and reports changes */
	require(flags_set(f, SZ, F1, F2, FLAG_END));
	require(flag_has(f, SZ, F1));
	require(flag_has(f, SZ, F2));

	/* No change when already set */
	require(!flags_set(f, SZ, F1, F2, FLAG_END));

	/* flags_clear clears multiple flags and reports changes */
	require(flags_clear(f, SZ, F1, FLAG_END));
	require(!flag_has(f, SZ, F1));
	require(flag_has(f, SZ, F2));

	/* No change when already cleared */
	require(!flags_clear(f, SZ, F1, FLAG_END));

	ok;
}

static int test_flags_init(void *state)
{
	bitflag f[SZ];

	flag_setall(f, SZ);
	flags_init(f, SZ, F1, F9, FLAG_END);

	require(flag_has(f, SZ, F1));
	require(flag_has(f, SZ, F9));
	require(!flag_has(f, SZ, F2));
	require(!flag_has(f, SZ, F8));
	eq(flag_count(f, SZ), 2);

	ok;
}

static int test_flags_mask(void *state)
{
	bitflag f[SZ];

	flag_setall(f, SZ);

	/* Mask keeps only specified flags */
	require(flags_mask(f, SZ, F1, F9, FLAG_END));
	require(flag_has(f, SZ, F1));
	require(flag_has(f, SZ, F9));
	require(!flag_has(f, SZ, F2));
	eq(flag_count(f, SZ), 2);

	/* Masking with same set returns false (no change) */
	require(!flags_mask(f, SZ, F1, F9, FLAG_END));

	ok;
}

const char *suite_name = "z-bitflag/bitflag";
struct test tests[] = {
	{ "flag_has",        test_flag_has        },
	{ "flag_next",       test_flag_next       },
	{ "flag_count",      test_flag_count      },
	{ "flag_is_empty",   test_flag_is_empty   },
	{ "flag_is_full",    test_flag_is_full    },
	{ "flag_on_off",     test_flag_on_off     },
	{ "flag_wipe_setall",test_flag_wipe_setall},
	{ "flag_negate",     test_flag_negate     },
	{ "flag_copy",       test_flag_copy       },
	{ "flag_union",      test_flag_union      },
	{ "flag_inter",      test_flag_inter      },
	{ "flag_diff",       test_flag_diff       },
	{ "flag_is_inter",   test_flag_is_inter   },
	{ "flag_is_subset",  test_flag_is_subset  },
	{ "flag_is_equal",   test_flag_is_equal   },
	{ "flags_test",      test_flags_test      },
	{ "flags_test_all",  test_flags_test_all  },
	{ "flags_set_clear", test_flags_set_clear },
	{ "flags_init",      test_flags_init      },
	{ "flags_mask",      test_flags_mask      },
	{ NULL, NULL }
};
