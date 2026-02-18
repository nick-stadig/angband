/* z-rand/rand.c - unit tests for z-rand */

#include "unit-test.h"
#include "z-rand.h"

NOSETUP
NOTEARDOWN

/*
 * Tests for deterministic calculation helpers (no RNG dependency).
 */

static int test_damcalc_minimise(void *state)
{
	/* MINIMISE: each die contributes 1 */
	eq(damcalc(1, 6, MINIMISE), 1);
	eq(damcalc(3, 8, MINIMISE), 3);
	eq(damcalc(0, 6, MINIMISE), 0);

	ok;
}

static int test_damcalc_maximise(void *state)
{
	/* MAXIMISE: each die contributes sides */
	eq(damcalc(1, 6, MAXIMISE), 6);
	eq(damcalc(3, 8, MAXIMISE), 24);
	eq(damcalc(2, 10, MAXIMISE), 20);

	ok;
}

static int test_damcalc_average(void *state)
{
	/* AVERAGE: num * (sides + 1) / 2 (integer division) */
	eq(damcalc(1, 6, AVERAGE), 3);   /* 1 * 7/2 = 3 */
	eq(damcalc(2, 6, AVERAGE), 7);   /* 2 * 7/2 = 7 */
	eq(damcalc(1, 8, AVERAGE), 4);   /* 1 * 9/2 = 4 */
	eq(damcalc(3, 4, AVERAGE), 7);   /* 3 * 5/2 = 7 */

	ok;
}

static int test_damcalc_zero_sides(void *state)
{
	/* Degenerate cases: sides <= 0 return 0 from damroll, but
	 * MINIMISE/MAXIMISE/AVERAGE don't call damroll */
	eq(damcalc(5, 0, MINIMISE), 5);  /* num * 1, sides irrelevant */
	eq(damcalc(5, 0, MAXIMISE), 0);  /* num * sides = 5 * 0 */
	eq(damcalc(0, 6, MAXIMISE), 0);  /* num = 0 */

	ok;
}

static int test_rand_range_equal(void *state)
{
	/* When A == B, rand_range must return A with no RNG call */
	eq(rand_range(5, 5), 5);
	eq(rand_range(-3, -3), -3);
	eq(rand_range(0, 0), 0);

	ok;
}

static int test_rand_range_with_fix(void *state)
{
	/* rand_fix(0) makes Rand_div return 0, so rand_range(A, B) == A */
	rand_fix(0);
	eq(rand_range(3, 10), 3);
	eq(rand_range(0, 100), 0);

	/* rand_fix(100) makes Rand_div(m) return m-1, so rand_range(A, B) == B */
	rand_fix(100);
	eq(rand_range(3, 10), 10);
	eq(rand_range(0, 100), 100);

	ok;
}

static int test_randcalc_minimise(void *state)
{
	random_value v;

	/* Simple base only */
	v.base = 5; v.dice = 0; v.sides = 0; v.m_bonus = 0;
	eq(randcalc(v, 0, MINIMISE), 5);

	/* base + dice * 1 (MINIMISE of damcalc) + 0 (m_bonus MINIMISE) */
	v.base = 2; v.dice = 3; v.sides = 6; v.m_bonus = 0;
	eq(randcalc(v, 0, MINIMISE), 5);  /* 2 + 3*1 + 0 */

	/* With m_bonus: MINIMISE of m_bonus_calc is 0 */
	v.base = 10; v.dice = 0; v.sides = 0; v.m_bonus = 5;
	eq(randcalc(v, 50, MINIMISE), 10);  /* 10 + 0 + 0 */

	ok;
}

static int test_randcalc_maximise(void *state)
{
	random_value v;

	/* base + dice*sides + m_bonus (all at max) */
	v.base = 2; v.dice = 2; v.sides = 4; v.m_bonus = 0;
	eq(randcalc(v, 0, MAXIMISE), 10);  /* 2 + 2*4 + 0 */

	/* m_bonus MAXIMISE == max */
	v.base = 0; v.dice = 0; v.sides = 0; v.m_bonus = 8;
	eq(randcalc(v, 0, MAXIMISE), 8);   /* 0 + 0 + 8 */

	ok;
}

static int test_randcalc_valid(void *state)
{
	random_value v;

	/* v = 5 + 1d6 + 0, range [6, 11] */
	v.base = 5; v.dice = 1; v.sides = 6; v.m_bonus = 0;
	require(randcalc_valid(v, 6));
	require(randcalc_valid(v, 11));
	require(randcalc_valid(v, 8));
	require(!randcalc_valid(v, 5));
	require(!randcalc_valid(v, 12));

	ok;
}

static int test_randcalc_varies(void *state)
{
	random_value v;

	/* No dice, no m_bonus: does not vary */
	v.base = 5; v.dice = 0; v.sides = 0; v.m_bonus = 0;
	require(!randcalc_varies(v));

	/* Has dice: varies */
	v.base = 5; v.dice = 1; v.sides = 6; v.m_bonus = 0;
	require(randcalc_varies(v));

	/* Has m_bonus: varies (min=0, max=m_bonus) */
	v.base = 0; v.dice = 0; v.sides = 0; v.m_bonus = 5;
	require(randcalc_varies(v));

	ok;
}

static int test_random_chance_scaled(void *state)
{
	random_chance c;

	/* 1/2 scaled to 100 = 50 */
	c.numerator = 1; c.denominator = 2;
	eq(random_chance_scaled(c, 100), 50);

	/* 7/13 scaled to 1000 = 538 */
	c.numerator = 7; c.denominator = 13;
	eq(random_chance_scaled(c, 1000), 538);

	/* 1/1 scaled to 100 = 100 */
	c.numerator = 1; c.denominator = 1;
	eq(random_chance_scaled(c, 100), 100);

	/* 0/10 scaled to 100 = 0 */
	c.numerator = 0; c.denominator = 10;
	eq(random_chance_scaled(c, 100), 0);

	ok;
}

static int test_m_bonus_calc_extremes(void *state)
{
	/* MINIMISE of m_bonus_calc is always 0 */
	eq(m_bonus_calc(10, 0, MINIMISE), 0);
	eq(m_bonus_calc(10, 100, MINIMISE), 0);

	/* MAXIMISE of m_bonus_calc is always max */
	eq(m_bonus_calc(10, 0, MAXIMISE), 10);
	eq(m_bonus_calc(20, 50, MAXIMISE), 20);

	/* AVERAGE: max * level / MAX_RAND_DEPTH */
	eq(m_bonus_calc(128, 64, AVERAGE), 64);  /* 128*64/128 = 64 */
	eq(m_bonus_calc(100, 0, AVERAGE), 0);
	eq(m_bonus_calc(100, 128, AVERAGE), 100);

	ok;
}

const char *suite_name = "z-rand/rand";
struct test tests[] = {
	{ "damcalc_minimise",     test_damcalc_minimise     },
	{ "damcalc_maximise",     test_damcalc_maximise     },
	{ "damcalc_average",      test_damcalc_average      },
	{ "damcalc_zero_sides",   test_damcalc_zero_sides   },
	{ "rand_range_equal",     test_rand_range_equal     },
	{ "rand_range_with_fix",  test_rand_range_with_fix  },
	{ "randcalc_minimise",    test_randcalc_minimise    },
	{ "randcalc_maximise",    test_randcalc_maximise    },
	{ "randcalc_valid",       test_randcalc_valid       },
	{ "randcalc_varies",      test_randcalc_varies      },
	{ "random_chance_scaled", test_random_chance_scaled },
	{ "m_bonus_calc_extremes",test_m_bonus_calc_extremes},
	{ NULL, NULL }
};
