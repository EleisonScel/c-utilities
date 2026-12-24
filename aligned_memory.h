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

/* File:
 * aligned_memory.h
 *
 * Description:
 * Portable aligned memory allocation, reallocation and free
 */

#ifndef ELEISON_SCEL_C_UTILITIES_ALIGNED_MEMORY_H
#define ELEISON_SCEL_C_UTILITIES_ALIGNED_MEMORY_H

#	include "safe_alloc.h"	/* SA_Result_Allocation */

#	include <stddef.h>		/* size_t */

enum am_result_status {
	AM_RESULT_INVALID_ALIGNMENT	= SA_RESULT_AMOUNT,
	AM_RESULT_AMOUNT			= SA_RESULT_AMOUNT + 1
};

/* Logic to choose the alignment backend
 *
 * Available backends and its requirements (in order of preferences unless forces):
 * - AM_BACKEND_WINDOWS	: alignment must be a power of two,
 *							1. _WIN32,
 *							2. C99
 * - AM_BACKEND_POSIX	: alignment must be a power of two and a multiple of a pointer size,
 *							1. _POSIX_C_SOURCE >= 200112L
 *							2. C99
 * - AM_BACKEND_STANDARD: alignment must be a power of two;
 *							support for extended alignments is implementation-defined
 *							1. C11 or newer,
 *							2. non-Windows system
 * - AM_BACKEND_FALLBACK:
 *		- default (AM_ALIGN_BITWISE = 1)					:
 *								: alignment must be a power of two
 *		- with AM_ALLOW_NON_POWER_OF_TWO_ALIGNMENT defined	:
 *								: any non-zero alignment representable by uintptr_t
 *									(uses a slower division-based method)
 *							1. uintptr_t
 *							2. AM_HAVE_LINEAR_ADDRESS_SPACE_AND_UINTPTR_T_ARITHMETIC = 1
 *							3. C99
 *
 * Available user macro definition before including the header:
 * - AM_FORCE_WINDOWS					: force Windows backend
 * - AM_FORCE_POSIX						: force POSIX backend
 * - AM_FORCE_C11						: force C11 backend
 * - AM_FORCE_FALLBACK					: force fallback backend
 * - AM_ALLOW_NON_POWER_OF_TWO_ALIGNMENT: allow non-power-of-two alignment in
 *												(AM_BACKEND_FALLBACK only)
 * - AM_NO_REALLOC						: exclude realloc and recalloc functions and
 *											reduce header size
 * - AM_NO_CALLOC						: exclude calloc and recalloc functions
 * - AM_HAVE_LINEAR_ADDRESS_SPACE_AND_UINTPTR_T_ARITHMETIC
 *										: take responsibility for ensuring that the implementation
 *											has linear address space and uintptr_t arithmetic is
 *											compatible with byte address arithmetic
 *											(required by AM_BACKEND_FALLBACK; must be 1)
 */

/* Function:
 * release an aligned memory block allocated by this module function
 *
 * Parameters:
 * buffer_pointer - pointer to memory block previously allocated by this module function
 */
void am_aligned_free(void * const restrict buffer_pointer);

/* Function:
 * allocate aligned memory block
 *
 * Parameters:
 * alignment					- desired address alignment
 * size							- size of memory block to allocate in bytes
 *
 * Returns:
 * .pointer				- pointer to allocated memory on SA_RESULT_SUCCESS, otherwise NULL
 * .status				-
 *		1. SA_RESULT_SUCCESS
 *		2. SA_RESULT_INVALID_ARGUMENT
 *		3. AM_RESULT_INVALID_ALIGNMENT
 *		4. SA_RESULT_OVERFLOW
 *		5. SA_RESULT_ALLOCATION_FAILURE
 */
struct SA_Result_Allocation am_aligned_malloc(const size_t alignment, const size_t size);
/* Function:
 * safe version of am_aligned_malloc with array bounds checking
 *
 * Parameters:
 * alignment					- desired address alignment
 * elements_amount				- amount of elements
 * element_size					- size of each element
 *
 * Returns:
 * .pointer				- pointer to allocated memory on SA_RESULT_SUCCESS, otherwise NULL
 * .status				-
 *		1. SA_RESULT_SUCCESS
 *		2. SA_RESULT_INVALID_ARGUMENT
 *		3. AM_RESULT_INVALID_ALIGNMENT
 *		4. SA_RESULT_OVERFLOW
 *		5. SA_RESULT_ALLOCATION_FAILURE
 */
struct SA_Result_Allocation am_aligned_malloc_array(const size_t alignment, const size_t elements_amount, const size_t element_size);
#	ifndef AM_NO_REALLOC
/* Function:
 * reallocate aligned memory block
 *
 * Precondition:
 * original_pointer				- must be previously allocated by this module function
 * size_new						- must be positive
 *
 * Parameters:
 * original_pointer				- existing aligned memory block
 * size_new						- size of desired memory block to reallocate
 *
 * Returns:
 * .pointer						- new memory block on SA_RESULT_SUCCESS, otherwise original_pointer
 * .status						-
 *		1. SA_RESULT_SUCCESS
 *		2. SA_RESULT_INVALID_ARGUMENT
 *		3. AM_RESULT_INVALID_ALIGNMENT (POSIX, STANDARD, FALLBACK)
 *		4. SA_RESULT_OVERFLOW
 *		5. SA_RESULT_ALLOCATION_FAILURE
 */
struct SA_Result_Allocation am_aligned_realloc(void * const restrict original_pointer, const size_t size_new);
/* Function:
 * safe version of am_aligned_realloc with array bounds checking
 *
 * Precondition:
 * original_pointer				- must be previously allocated by this module function
 * elements_amount				- must be positive
 * element_size					- must be positive
 *
 * Parameters:
 * original_pointer				- existing aligned memory block
 * elements_amount				- amount of elements
 * element_size					- size of each element
 *
 * Returns:
 * .pointer						- new memory block on SA_RESULT_SUCCESS, otherwise original_pointer
 * .status						-
 *		1. SA_RESULT_SUCCESS
 *		2. SA_RESULT_INVALID_ARGUMENT
 *		3. AM_RESULT_INVALID_ALIGNMENT (POSIX, STANDARD, FALLBACK)
 *		4. SA_RESULT_OVERFLOW
 *		5. SA_RESULT_ALLOCATION_FAILURE
 */
struct SA_Result_Allocation am_aligned_realloc_array(void * const restrict original_pointer, const size_t elements_amount, const size_t element_size);
#		ifndef AM_NO_CALLOC
/* Function:
 * reallocate aligned memory block and zero out a specified tail portion
 *
 * Precondition:
 * original_pointer				- must be previously allocated by this module function
 * nullification_from_byte		- must be less or equal to size_new
 * size_new						- must be positive
 *
 * Parameters:
 * original_pointer				- existing aligned memory block
 * nullification_from_byte		- byte offset to start nullification from
 * size_new						- new total size of memory block in bytes
 *
 * Returns:
 * .pointer						- new memory block on SA_RESULT_SUCCESS, otherwise original_pointer
 * .status						-
 *		1. SA_RESULT_SUCCESS
 *		2. SA_RESULT_INVALID_ARGUMENT
 *		3. AM_RESULT_INVALID_ALIGNMENT (POSIX, STANDARD, FALLBACK)
 *		4. SA_RESULT_OVERFLOW
 *		5. SA_RESULT_ALLOCATION_FAILURE
 */
struct SA_Result_Allocation am_aligned_recalloc(void * const restrict original_pointer, const size_t nullification_from_byte, const size_t size_new);
/* Function:
 * safe version of am_aligned_recalloc with array bounds checking
 *
 * Precondition:
 * original_pointer				- must be previously allocated by this module function
 * elements_amount				- must be positive
 * element_size					- must be positive
 * nullification_from_element	- must be less or equal to elements_amount
 *
 * Parameters:
 * original_pointer				- existing aligned memory block
 * nullification_from_element	- element to start nullification from
 * elements_amount				- amount of elements
 * element_size					- size of each element
 *
 * Returns:
 * .pointer						- new memory block on SA_RESULT_SUCCESS, otherwise original_pointer
 * .status						-
 *		1. SA_RESULT_SUCCESS
 *		2. SA_RESULT_INVALID_ARGUMENT
 *		3. AM_RESULT_INVALID_ALIGNMENT (POSIX, STANDARD, FALLBACK)
 *		4. SA_RESULT_OVERFLOW
 *		5. SA_RESULT_ALLOCATION_FAILURE
 */
struct SA_Result_Allocation am_aligned_recalloc_array(void * const restrict original_pointer, const size_t nullification_from_element, const size_t elements_amount, const size_t element_size);
#		endif /* AM_NO_CALLOC */
#	endif /* AM_NO_REALLOC */
#	ifndef AM_NO_CALLOC
/* Function:
 * allocate zero-initialized aligned memory for an array
 *
 * Parameters:
 * alignment					- desired address alignment
 * elements_amount				- amount of elements
 * element_size					- size of each element
 *
 * Returns:
 * .pointer						- pointer to allocated memory on SA_RESULT_SUCCESS, otherwise NULL
 * .status						-
 *		1. SA_RESULT_SUCCESS
 *		2. SA_RESULT_INVALID_ARGUMENT
 *		3. AM_RESULT_INVALID_ALIGNMENT
 *		4. SA_RESULT_OVERFLOW
 *		5. SA_RESULT_ALLOCATION_FAILURE
 */
struct SA_Result_Allocation am_aligned_calloc(const size_t alignment, const size_t elements_amount, const size_t element_size);
#	endif /* AM_NO_CALLOC */

#endif /* ELEISON_SCEL_C_UTILITIES_ALIGNED_MEMORY_H */
