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

#	include <stddef.h>		/* size_t	*/
#	include <stdbool.h>		/* bool		*/

/* Logic to choose the alignment backend
 *
 * Available backends and its requirements (in order of preferences unless forces):
 * - AM_BACKEND_WINDOWS	: alignment must be a power of two,
 *							. _WIN32,
 *							. C99
 * - AM_BACKEND_POSIX	: alignment must be a power of two and a multiple of a pointer size,
 *							. _POSIX_C_SOURCE >= 200112L
 *							. C99
 * - AM_BACKEND_STANDARD: alignment must be a power of two,
 *							. C11,
 *							. non-Windows system
 * - AM_BACKEND_FALLBACK:
 *		- default (AM_ALIGN_BITWISE = 1)					:
 *								: pointer size and alignment must be a power of two
 *		- with AM_ALLOW_NON_POWER_OF_TWO_ALIGNMENT defined	:
 *								: any non-zero alignment allowed
 *									(uses a slower division-based method)
 *							. uintptr_t
 *							. C99
 *
 * Available user macro definition before including the header:
 * - AM_FORCE_WINDOWS					: force Windows backend
 * - AM_FORCE_POSIX						: force POSIX backend
 * - AM_FORCE_C11						: force C11 backend
 * - AM_FORCE_FALLBACK					: force fallback backend
 * - AM_ALLOW_NON_POWER_OF_TWO_ALIGNMENT: allow non-power-of-two alignment in
 *												(AM_BACKEND_FALLBACK only)
 * - AM_NO_REALLOC						: exclude realloc function and reduce header size
 * - AM_NO_CALLOC						: exclude calloc
 */

/* Function:
 * release a raw memory block allocated with an am_aligned_malloc
 *
 * Parameters:
 * buffer_pointer - pointer to memory block previously allocated with an am_aligned_malloc
 */
void am_aligned_free(void * restrict buffer_pointer);

/* Function:
 * allocate aligned memory block
 *
 * Precondition:
 * are_arguments_valid_pointer	- isn't a NULL
 *
 * Parameters:
 * alignment					- desired address alignment
 * size							- size of memory block to allocate in bytes
 * are_arguments_valid_pointer	- incorrect arguments output flag
 *
 * Returns:
 * pointer						- allocation successful
 * NULL							- invalid size or allocation attempt failed
 */
void * am_aligned_malloc(size_t alignment, size_t size, bool are_arguments_valid_pointer[static restrict 1]);
/* Function:
 * safe version of am_aligned_malloc with array bounds checking
 *
 * Precondition:
 * are_arguments_valid_pointer	- isn't a NULL
 *
 * Parameters:
 * alignment					- desired address alignment
 * elements_amount				- amount of elements
 * element_size					- size of each element
 * are_arguments_valid_pointer	- incorrect arguments output flag
 *
 * Returns:
 * pointer						- allocation successful
 * NULL							- invalid size or allocation attempt failed
 */
void * am_aligned_malloc_array(size_t alignment, size_t elements_amount, size_t element_size, bool are_arguments_valid_pointer[static restrict 1]);
#	ifndef AM_NO_REALLOC
/* Function:
 * reallocate aligned memory block
 *
 * Precondition:
 * original_pointer				- must be previously allocated with an am_aligned_malloc
 * size_new						- must be positive
 * are_arguments_valid_pointer	- isn't a NULL
 *
 * Parameters:
 * original_pointer				- existing aligned memory block
 * size_new						- size of desired memory block to reallocate
 * are_arguments_valid_pointer	- incorrect arguments output flag
 *
 * Returns:
 * pointer						- allocation successful
 * NULL							- invalid size or allocation attempt failed
 */
void * am_aligned_realloc(void * restrict original_pointer, size_t size_new, bool are_arguments_valid_pointer[static restrict 1]);
/* Function:
 * safe version of am_aligned_realloc with array bounds checking
 *
 * Precondition:
 * original_pointer				- must be previously allocated with an am_aligned_malloc
 * elements_amount				- must be positive
 * element_size					- must be positive
 * are_arguments_valid_pointer	- isn't a NULL
 *
 * Parameters:
 * original_pointer				- existing aligned memory block
 * elements_amount				- amount of elements
 * element_size					- size of each element
 * are_arguments_valid_pointer	- incorrect arguments output flag
 *
 * Returns:
 * pointer						- allocation successful
 * NULL							- invalid size or allocation attempt failed
 */
void * am_aligned_realloc_array(void * restrict original_pointer, size_t elements_amount, size_t element_size, bool are_arguments_valid_pointer[static restrict 1]);
#		ifndef AM_NO_CALLOC
/* Function:
 * reallocate aligned memory block and zero out a specified tail portion
 *
 * Precondition:
 * original_pointer				- must be previously allocated with an am_aligned_malloc
 * size_new						- must be positive
 * are_arguments_valid_pointer	- isn't a NULL
 *
 * Parameters:
 * original_pointer				- existing aligned memory block
 * nullification_from_byte		- size of memory block from the beginning to save
 * size_new						- new total size of memory block in bytes
 * are_arguments_valid_pointer	- incorrect arguments output flag
 *
 * Returns:
 * pointer						- allocation successful
 * NULL							- invalid size or allocation attempt failed
 */
void * am_aligned_recalloc(void * restrict original_pointer, size_t nullification_from_byte, size_t size_new, bool are_arguments_valid_pointer[static restrict 1]);
/* Function:
 * safe version of am_aligned_recalloc with array bounds checking
 *
 * Precondition:
 * original_pointer				- must be previously allocated with an am_aligned_malloc
 * elements_amount				- must be positive
 * element_size					- must be positive
 * nullification_from_element	- must be less or equal to elements_amount
 * are_arguments_valid_pointer	- isn't a NULL
 *
 * Parameters:
 * original_pointer				- existing aligned memory block
 * nullification_from_element	- amount of elements from the beginning to save
 * elements_amount				- amount of elements
 * element_size					- size of each element
 * are_arguments_valid_pointer	- incorrect arguments output flag
 *
 * Returns:
 * pointer						- allocation successful
 * NULL							- invalid size or allocation attempt failed
 */
void * am_aligned_recalloc_array(void * restrict original_pointer, size_t nullification_from_element, size_t elements_amount, size_t element_size, bool are_arguments_valid_pointer[static restrict 1]);
#		endif /* AM_NO_CALLOC */
#	endif /* AM_NO_REALLOC */
#	ifndef AM_NO_CALLOC
/* Function:
 * allocate zero-initialized aligned memory for an array
 *
 * Precondition:
 * are_arguments_valid_pointer	- isn't a NULL
 *
 * Parameters:
 * alignment					- desired address alignment
 * elements_amount				- amount of elements
 * element_size					- size of each element
 * are_arguments_valid_pointer	- incorrect arguments output flag
 *
 * Returns:
 * pointer						- allocation successful
 * NULL							- invalid size or allocation attempt failed
 */
void * am_aligned_calloc(size_t alignment, size_t elements_amount, size_t element_size, bool are_arguments_valid_pointer[static restrict 1]);
#	endif /* AM_NO_CALLOC */

#endif/* ELEISON_SCEL_C_UTILITIES_ALIGNED_MEMORY_H */
