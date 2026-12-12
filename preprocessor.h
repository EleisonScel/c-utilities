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

#endif /* ELEISON_SCEL_C_UTILITIES_PREPROCESSOR_H */
