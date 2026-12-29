/* Copyright 2026 EleisonScel
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *	http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

#pragma once

#ifndef ELEISON_SCEL_C_UTILITIES_PREPROCESSOR_H
#define ELEISON_SCEL_C_UTILITIES_PREPROCESSOR_H

#	if defined(__cplusplus) || defined(_MSVC_LANG)
#		error "It is supposed not to work with C++"
#	endif

/* No version exists, no support */
#	define PP_STANDARD_C_FUTURE				(-1L)
#	define PP_STANDARD_C_UNKNOWN			0L
#	define PP_STANDARD_C_VERSION_UNKNOWN	0L

#	define PP_STANDARD_C_1989_OR_1990	198990L
#	define PP_STANDARD_C_1994			199409L
#	define PP_STANDARD_C_1999			199901L
#	define PP_STANDARD_C_2011			201112L
#	define PP_STANDARD_C_2017			201710L
#	define PP_STANDARD_C_2023			202311L

#	define PP_STANDARD_C_NEWEST_KNOWN	PP_STANDARD_C_2023

#	ifndef PP_STANDARD_C
#		ifdef __STDC__
#			define PP_STANDARD_C (__STDC__ + 0L)
#		else
#			define PP_STANDARD_C PP_STANDARD_C_UNKNOWN
#		endif
#	endif

/* to explicitly identify C89_OR_C90, define PP_STANDARD_C_CURRENT as PP_STANDARD_C_1989_OR_1990.
 * PP_STANDARD_C_VERSION alone cannot identify these standards
 * because __STDC_VERSION__ is not defined for them.
 */
#	ifndef PP_STANDARD_C_VERSION
#		ifdef __STDC_VERSION__
#			define PP_STANDARD_C_VERSION (__STDC_VERSION__ + 0L)
#		else
#			define PP_STANDARD_C_VERSION PP_STANDARD_C_VERSION_UNKNOWN
#		endif
#	endif

/* PP_STANDARD_C_CURRENT is classified as follows:
 * - documented C versions, at the time of writing this code, are mapped to their corresponding
 *		constants;
 * - versions greater than PP_STANDARD_C_NEWEST_KNOWN are classified as PP_STANDARD_C_FUTURE;
 * - all other unrecognized versions are classified as PP_STANDARD_C_UNKNOWN;
 *
 * RAW comparison macros compare PP_STANDARD_C_VERSION directly and accept any available nonzero
 *  numeric version.
 *
 * KNOWN comparison macros reject PP_STANDARD_C_UNKNOWN, compare recognized versions using
 * PP_STANDARD_C_CURRENT, and compare PP_STANDARD_C_FUTURE versions using PP_STANDARD_C_VERSION.
 */
#	ifndef PP_STANDARD_C_CURRENT
#		if PP_STANDARD_C_VERSION == PP_STANDARD_C_1994
#			define PP_STANDARD_C_CURRENT	PP_STANDARD_C_1994
#		elif PP_STANDARD_C_VERSION == PP_STANDARD_C_1999
#			define PP_STANDARD_C_CURRENT	PP_STANDARD_C_1999
#		elif PP_STANDARD_C_VERSION == PP_STANDARD_C_2011
#			define PP_STANDARD_C_CURRENT	PP_STANDARD_C_2011
#		elif PP_STANDARD_C_VERSION == PP_STANDARD_C_2017
#			define PP_STANDARD_C_CURRENT	PP_STANDARD_C_2017
#		elif PP_STANDARD_C_VERSION == PP_STANDARD_C_2023
#			define PP_STANDARD_C_CURRENT	PP_STANDARD_C_2023
/* in case of future change, that is intentional */
#		elif PP_STANDARD_C_VERSION == PP_STANDARD_C_NEWEST_KNOWN
#			define PP_STANDARD_C_CURRENT	PP_STANDARD_C_NEWEST_KNOWN
#		elif PP_STANDARD_C_VERSION > PP_STANDARD_C_NEWEST_KNOWN
#			define PP_STANDARD_C_CURRENT	PP_STANDARD_C_FUTURE
/* C89, C90: __STDC__ is defined but __STDC_VERSION__ is not;
 * if this heuristic isn't correct, define:
 * PP_STANDARD_C_VERSION in the range [C94; PP_STANDARD_C_NEWEST_KNOWN] in the set of KNOWN values
 *  or
 * PP_STANDARD_C_CURRENT manually
 */
#		elif PP_STANDARD_C_VERSION == PP_STANDARD_C_VERSION_UNKNOWN && PP_STANDARD_C == 1L
#			define PP_STANDARD_C_CURRENT	PP_STANDARD_C_1989_OR_1990
#		else
#			define PP_STANDARD_C_CURRENT	PP_STANDARD_C_UNKNOWN
#		endif
#	endif /* PP_STANDARD_C_CURRENT */

/* Version comparison macros:
 * 1. RAW
 *  do not depend on PP_STANDARD_C_CURRENT, works with raw numeric value of PP_STANDARD_C_VERSION;
 *  doesn't require the version to correspond to a standard C documented values.
 *
 * 2. KNOWN
 *  depend on PP_STANDARD_C_CURRENT values, works with the standard C documented values;
 *  future versions (greater than PP_STANDARD_C_NEWEST_KNOWN) are compared via
 *  PP_STANDARD_C_VERSION. Unknown versions are rejected.
 */
#	define PP_STANDARD_C_IS_AT_LEAST_RAW(V)								\
		(PP_STANDARD_C_VERSION != PP_STANDARD_C_VERSION_UNKNOWN && PP_STANDARD_C_VERSION >= (V))

#	define PP_STANDARD_C_IS_AT_LEAST_KNOWN(V)							\
		(PP_STANDARD_C_CURRENT != PP_STANDARD_C_UNKNOWN &&				\
		((PP_STANDARD_C_CURRENT == PP_STANDARD_C_FUTURE)				\
			? (PP_STANDARD_C_VERSION != PP_STANDARD_C_VERSION_UNKNOWN &&\
				PP_STANDARD_C_VERSION >= (V))							\
			: PP_STANDARD_C_CURRENT >= (V)))

#	define PP_STANDARD_C_IS_AT_MOST_RAW(V)								\
		(PP_STANDARD_C_VERSION != PP_STANDARD_C_VERSION_UNKNOWN && PP_STANDARD_C_VERSION <= (V))

#	define PP_STANDARD_C_IS_AT_MOST_KNOWN(V)							\
		(PP_STANDARD_C_CURRENT != PP_STANDARD_C_UNKNOWN &&				\
		((PP_STANDARD_C_CURRENT == PP_STANDARD_C_FUTURE)				\
			? (PP_STANDARD_C_VERSION != PP_STANDARD_C_VERSION_UNKNOWN &&\
				PP_STANDARD_C_VERSION <= (V))							\
			: PP_STANDARD_C_CURRENT <= (V)))

#	define PP_STANDARD_C_IS_IN_RANGE_RAW(O, X)							\
		(PP_STANDARD_C_IS_AT_LEAST_RAW(O) && PP_STANDARD_C_IS_AT_MOST_RAW(X))

#	define PP_STANDARD_C_IS_IN_RANGE_KNOWN(O, X)						\
		(PP_STANDARD_C_IS_AT_LEAST_KNOWN(O) && PP_STANDARD_C_IS_AT_MOST_KNOWN(X))

#	define PP_UINT8_MAX				0xFFu
#	define PP_INT8_MAX				0x7F
#	define PP_INT8_MIN				(-PP_INT8_MAX - 1)

#	define PP_UINT16_MAX			0xFFFFU
#	define PP_INT16_MAX				0x7FFFL
#	define PP_INT16_MIN				(-PP_INT16_MAX - 1)

#	define PP_UINT32_MAX			0xFFFFFFFFU
#	define PP_INT32_MAX				0x7FFFFFFFL

#	ifndef PP_UINT64_MAX
#		if PP_STANDARD_C_IS_IN_RANGE_KNOWN(PP_STANDARD_C_1999, PP_STANDARD_C_2023)
#			define PP_UINT64_MAX	0xFFFFFFFFFFFFFFFFULL
#		endif
#	endif

#	ifndef PP_INT64_MAX
#		if PP_STANDARD_C_IS_IN_RANGE_KNOWN(PP_STANDARD_C_1999, PP_STANDARD_C_2023)
#			define PP_INT64_MAX		0x7FFFFFFFFFFFFFFFLL
#		endif
#	endif

#	define PP_STRINGIFY_EXPANDED(V)	#V
#	define PP_STRINGIFY(V)			PP_STRINGIFY_EXPANDED(V)

#	define PP_CONCAT_EXPANDED(O, X)	O ## X
#	define PP_CONCAT(O, X)			PP_CONCAT_EXPANDED(O, X)

#	define PP_FILE					__FILE__
#	define PP_LINE					__LINE__
#	define PP_DATE					__DATE__
#	define PP_TIME					__TIME__

#	ifdef __has_attribute
#		define PP_HAS_ATTRIBUTE(V)				__has_attribute(V)
#		define PP_HAVE_HAS_ATTRIBUTE			1
#	else
#		define PP_HAS_ATTRIBUTE(V)				0
#		define PP_HAVE_HAS_ATTRIBUTE			0
#	endif

#	ifdef __has_builtin
#		define PP_HAS_BUILTIN(V)				__has_builtin(V)
#		define PP_HAVE_HAS_BUILTIN				1
#	else
#		define PP_HAS_BUILTIN(V)				0
#		define PP_HAVE_HAS_BUILTIN				0
#	endif

#	ifdef __has_c_attribute
#		define PP_HAS_C_ATTRIBUTE(V)			__has_c_attribute(V)
#		define PP_HAVE_HAS_C_ATTRIBUTE			1
#	else
#		define PP_HAS_C_ATTRIBUTE(V)			0
#		define PP_HAVE_HAS_C_ATTRIBUTE			0
#	endif

#	ifdef __has_declspec_attribute
#		define PP_HAS_DECLSPEC_ATTRIBUTE(V)		__has_declspec_attribute(V)
#		define PP_HAVE_HAS_DECLSPEC_ATTRIBUTE	1
#	else
#		define PP_HAS_DECLSPEC_ATTRIBUTE(V)		0
#		define PP_HAVE_HAS_DECLSPEC_ATTRIBUTE	0
#	endif

#	ifdef __has_embed
#		define PP_HAS_EMBED(V)					__has_embed(V)
#		define PP_HAVE_HAS_EMBED				1
#	else
#		define PP_HAS_EMBED(V)					0
#		define PP_HAVE_HAS_EMBED				0
#	endif

#	ifdef __has_extension
#		define PP_HAS_EXTENSION(V)				__has_extension(V)
#		define PP_HAVE_HAS_EXTENSION			1
#	else
#		define PP_HAS_EXTENSION(V)				0
#		define PP_HAVE_HAS_EXTENSION			0
#	endif

#	ifdef __has_feature
#		define PP_HAS_FEATURE(V)				__has_feature(V)
#		define PP_HAVE_HAS_FEATURE				1
#	else
#		define PP_HAS_FEATURE(V)				0
#		define PP_HAVE_HAS_FEATURE				0
#	endif

#	ifdef __has_include
#		define PP_HAS_INCLUDE(V)				__has_include(V)
#		define PP_HAVE_HAS_INCLUDE				1
#	else
#		define PP_HAS_INCLUDE(V)				0
#		define PP_HAVE_HAS_INCLUDE				0
#	endif

#	ifdef __has_include_next
#		define PP_HAS_INCLUDE_NEXT(V)			__has_include_next(V)
#		define PP_HAVE_HAS_INCLUDE_NEXT			1
#	else
#		define PP_HAS_INCLUDE_NEXT(V)			0
#		define PP_HAVE_HAS_INCLUDE_NEXT			0
#	endif

#	ifdef __has_warning
#		define PP_HAS_WARNING(V)				__has_warning(V)
#		define PP_HAVE_HAS_WARNING				1
#	else
#		define PP_HAS_WARNING(V)				0
#		define PP_HAVE_HAS_WARNING				0
#	endif

#	ifdef __is_identifier
#		define PP_IS_IDENTIFIER(V)				__is_identifier(V)
#		define PP_HAVE_IS_IDENTIFIER			1
#	else
#		define PP_IS_IDENTIFIER(V)				0
#		define PP_HAVE_IS_IDENTIFIER			0
#	endif

/* (Hallvard B. Furuseth algorithm)
 *
 * Input value must be of the form 2^k - 1, where:
 *	1 <= k < 30 * (2^30 - 1)
 *	and
 *	Input value must not exceed the lesser of:
 *		PREPROCESSOR_MAXIMUM
 *		2^32_212_254_689 - 1
 *
 *	PREPROCESSOR_MAXIMUM:
 *		[C99; C23] - UINTMAX_MAX/ INTMAX_MAX
 *		[C89; C95] - ULONG_MAX	/ LONG_MAX
 *		depending on signedness of the input value;
 *
 * therefore the effective limit is determined primarily by the PREPROCESSOR_MAXIMUM.
 *
 * Number of significant bits is calculated as the sum of:
 * - the number of bits in complete 30 bit blocks
 * - the number of bits in complete 5 bit blocks
 * - the number of remaining bits from 0 to 4
 *
 * Block sizes may be chosen freely, provided that they satisfy the following properties:
 *	1. bigger block % smaller block = 0
 *		that is required to prevent bigger block values from affecting the modulo calculation
 *		for the smaller block.
 *	2. bigger block != smaller block
 *	3. 2^bigger block - 1 is representable in preprocessor arithmetic
 *	4. The maximum number of terms in the sum of the powers of the smaller block must be less than
 *		the maximum value representable in the number of bits of the smaller block.
 *
 * 30 is chosen as biggest suitable for any C standard (long is at least 32 bits,
 *  including the sign bit) that can be evenly divided by a smaller block size.
 * A 31 bit block has no suitable smaller block size; its only smaller divisor is 1, which fails
 *	condition 4.
 *
 * 5 is the smallest suitable number from the list of 30 divisors;
 * ------------------------------------------------------------------------------------------------
 * divisors of 30 (smaller block bits size)	|	terms	|	smaller block maximum	|	Suitability
 * -----------------------------------------|-----------|---------------------------|--------------
 * 1										|	29		|	1						|	no
 * 2										|	14		|	3						|	no
 * 3										|	9		|	7						|	no
 * 5										|	5		|	31						|	yes
 * 6										|	4		|	63						|	yes
 * 10										|	2		|	1023					|	yes
 * 15										|	1		|	32767					|	yes
 *-------------------------------------------------------------------------------------------------
 *
 * other suitable block sizes may also be used, just with smaller block maximum (63, 1023, 32767)
 *	instead of 31 and such formulas for the remaining bits:
 * 6)	5 - 22 / (value % 63 + 4)
 *	and for 10 and 15 the same smaller block maximum-based formula isn't suitable;
 *	so it requires to use a straight way:
 * 10, 15)
 *	PP_REST_BITS(V) / smaller block maximum ->
 *	PP_REST_BITS(V) =
 *		(((V) >= 2^1 - 1) + ((V) >= 2^2 - 1) + ... + ((V) >= 2^(divider of 30 - 1) - 1))
 *
 * V is the remainder modulo the smaller block maximum
 *
 * 1. amount of bits in 30 bit blocks:
 *		2^30 % (2^30 - 1) = 1
 *
 *		1. 2 ^ (remains amount of bits after 30 bit blocks) = value % (2^30 - 1) + 1
 *		2. 2 ^ (power multiple of 30) (without remaining bits) - 1 =
 *			value / 2 ^ (remains amount of bits after 30 bit blocks)
 *		3. sum of powers of 30 =
 *			(2 ^ (power multiple of 30) (without remaining bits) - 1) / (2^30 - 1)
 *		4. amount of 30 bit blocks = sum of powers of 30 % (2^30 - 1)
 *		5. amount of bits in 30 bit blocks = amount of 30 bit blocks * 30
 *
 * 2. amount of bits in 5 bit blocks:
 *		2^5 % (2^5 - 1) = 1
 *
 *		1. 2 ^ (remains amount of bits after 5 bit blocks) = value % (2^5 - 1) + 1
 *		2. 2 ^ (power multiple of 5) (without remaining bits) - 1 =
 *			(2 ^ (remains amount of bits after 30 bit blocks) - 1) /
 *			2 ^ (remains amount of bits after 5 bit blocks)
 *		3. sum of powers of 5 =
 *			(2 ^ (power multiple of 5) (without remaining bits) - 1) / (2^5 - 1)
 *		4. amount of 5 bit blocks = sum of powers of 5 % (2^5 - 1)
 *		5. amount of bits in 5 bit blocks = amount of 5 bit blocks * 5
 *
 * 3. amount of remaining bits:
 *		value = 2 ^ maximum power - 1
 *		maximum power =
 *			amount of bits in 30 bit blocks + amount of bits in 5 bit blocks + remaining bits
 *
 *		Since 30 and 5 follow the first property:
 *			2 ^ maximum power % 31 = 2 ^ remaining bits % 31
 *
 *		Therefore:
 *			value % 31 =
 *			(2 ^ maximum power - 1) % 31 =
 *			(2 ^ remaining bits - 1) % 31
 *
 *		remaining in [0, 1, 2, 3, 4]		=>
 *		2 ^ remaining in [1, 2, 4, 8, 16]	=>
 *		2 ^ remaining % 31					=>
 *			2 ^ remaining 
 *
 *		Every possible value and its needed result:
 *		value % 31		:	0	1	3	7	15
 *		remaining bits	:	0	1	2	3	4
 *
 *		it's easy to see it requires log_2(value % 31 + 1) to get a result but since we can't do
 *		that in a preprocessor (which is senseless); to obtain number of remaining bits let's
 *		search result and original values properties:
 *			it isn't easy to see number properties without logarithm here, so let's just revert it:
 *
 *		original values	:	0	1	3	7	15
 *		needed result	:	4	3	2	1	0
 *
 *		1. therefore its obvious we have to find number of times the original value fits into
 *		something, - because the bigger number the smaller result, - and therefore it's a divider;
 *
 *		2. Since 0 can't be a divider, and negative divider doesn't work here, - since some results
 *			are positive, - the formula shall have such a form:
 *			big value / (value + deficient) = result
 *
 *		And with actual values it is:
 *			big value / (15+ deficient) = 0
 *			big value / (7 + deficient) = 1
 *			big value / (3 + deficient) = 2
 *			big value / (1 + deficient) = 3
 *			big value / (0 + deficient) = 4
 *
 *		from this, these properties obvious:
 *			4 <= big value < 15 + deficient
 *			4 * deficient <= big value
 *		therefore
 *			4 * deficient <= big value < 15 + deficient
 *		therefore
 *			4 * deficient < 15 + deficient
 *			deficient < 5
 *		therefore
 *			1. deficient in [1; 4]
 *		therefore
 *			4 * min(1; 4) <= big value < 15 + max(1; 4)
 *			2. big value in [4; 18]
 *
 *		then we get the following system of inequalities:
 *			[ big value < 15 + deficient
 *			[ 1 * (7 + deficient) <= big value < 2 * (7 + deficient)
 *			[ 2 * (3 + deficient) <= big value < 3 * (3 + deficient)
 *			[ 3 * (1 + deficient) <= big value < 4 * (1 + deficient)
 *			[ 4 * (0 + deficient) <= big value < 5 * (0 + deficient)
 *		which simplifies to:
 *		maximum(
 *			1 * (7 + deficient),
 *			2 * (3 + deficient),
 *			3 * (1 + deficient),
 *			4 * (0 + deficient)
 *		)
 *			<= big value <
 *		minimum(
 *			15 + deficient,
 *			2 * (7 + deficient),
 *			3 * (3 + deficient),
 *			4 * (1 + deficient),
 *			5 * (0 + deficient)
 *		)
 *
 *		and the results of it are:
 *			big value in [12, 13, 14] with deficient in {3}
 *			big value in [16, 17, 18] with deficient in {4}
 *
 *		since the results are previously reverted, let's reverse it from
 *			[4, 3, 2, 1, 0]
 *				back to
 *			[0, 1, 2, 3, 4]
 *		which is equal to:
 *			[
 *				4 - 4,
 *				4 - 3,
 *				4 - 2,
 *				4 - 1,
 *				4 - 0
 *			]
 *		or in formula:
 *			4 - big value / (value + 3) = result
 *
 *		12 here is chosen as smallest and may be replaced by 13 or 14, it doesn't affect the result
 *
 * 4. Result:
 *		amount of bits in 30 bit blocks+
 *		amount of bits in 5 bit blocks +
 *		amount of remaining bits
 */
#define PP_SIGNIFICANT_BITS_BY_MAX(V)								\
	((V) / ((V) % 0x3fffffffL + 1) / 0x3fffffffL % 0x3fffffffL * 30	\
	+ (V) % 0x3fffffffL / ((V) % 31 + 1) / 31 % 31 * 5				\
	+ 4 - 12 / ((V) % 31 + 3)										)

#define PP_SIGNIFICANT_BITS_BY_MAX_VALIDATION(V) (								\
	(V) > 0 && ((V) | ((V) / 2)) == (V) && PP_SIGNIFICANT_BITS_BY_MAX(V) != 0 &&\
	((V) >> (PP_SIGNIFICANT_BITS_BY_MAX(V) - 1)) == 1)							\

#define PP_SIGNIFICANT_BITS_BY_MAX_STATICALLY_ASSERTED(V)									\
	(PP_SIGNIFICANT_BITS_BY_MAX_VALIDATION(V)												\
		? PP_SIGNIFICANT_BITS_BY_MAX(V) : (0 + (int) (0 *									\
	sizeof(struct { int o; int : (PP_SIGNIFICANT_BITS_BY_MAX_VALIDATION(V) ? 1 : -1);})))	)

#endif /* ELEISON_SCEL_C_UTILITIES_PREPROCESSOR_H */
