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

#ifndef ELEISON_SCEL_C_UTILITIES_SAFE_ALLOC_H
#define ELEISON_SCEL_C_UTILITIES_SAFE_ALLOC_H

#	include "assert_m.h"			/* assert_check_m	*/
#	include "safe_multiplication.h"	/* sa_ovf_mul_size_t*/

#	include <string.h> /* memset	*/

#	include <stddef.h> /* size_t	*/
#	include <stdlib.h> /* malloc	*/
#	include <stdbool.h>/* bool		*/

static inline size_t sa_check_array_bounds(size_t elements_amount, size_t element_size);

/* Function:
 * safe version of malloc with array bounds checking
 *
 * Precondition:
 * is_size_valid_pointer- is not a NULL
 * elements_amount		- non-zero
 * element_size			- non-zero
 *
 * Parameters:
 * elements_amount		- desired amount of elements
 * element_size			- size of each element
 * is_size_valid_pointer- output flag indicating whether size is valid
 *
 * Returns:
 * pointer				- allocation successful
 * NULL					- invalid size or allocation attempt failed
 */
static inline void * sa_malloc_array(
		size_t elements_amount, size_t element_size, bool is_size_valid_pointer[static restrict 1]
	)
{
	size_t total_bytes = sa_check_array_bounds( elements_amount, element_size );

	if(	total_bytes == 0 ) {
		*is_size_valid_pointer = false;
		return NULL;
	}

	*is_size_valid_pointer = true;
	return malloc(total_bytes);
}

/* Function:
 * safe version of calloc with array bounds checking
 *
 * Precondition:
 * is_size_valid_pointer- is not a NULL
 * elements_amount		- non-zero
 * element_size			- non-zero
 *
 * Parameters:
 * elements_amount		- desired amount of elements
 * element_size			- size of each element
 * is_size_valid_pointer- output flag indicating whether size is valid
 *
 * Returns:
 * pointer				- allocation successful
 * NULL					- invalid size or allocation attempt failed
 */
static inline void * sa_calloc_array(
		size_t elements_amount, size_t element_size, bool is_size_valid_pointer[static restrict 1]
	)
{
	if(	sa_check_array_bounds( elements_amount, element_size ) == 0 ) {
		*is_size_valid_pointer = false;
		return NULL;
	}

	*is_size_valid_pointer = true;
	return calloc( elements_amount, element_size );
}

/* Function:
 * safe version of realloc with array bounds checking
 *
 * Precondition:
 * original_pointer			- valid pointer to an allocated memory block
 * elements_amount			- non-zero
 * element_size				- non-zero
 * is_size_valid_pointer	- is not a NULL,
 *							 doesn't alias the memory pointed to by original_pointer
 *
 * Parameters:
 * original_pointer			- original memory pointer
 * elements_amount			- desired amount of elements
 * element_size				- size of each element
 * is_size_valid_pointer	- output flag indicating whether size is valid
 *
 * Returns:
 * pointer					- allocation successful
 * NULL						- invalid size or reallocation attempt failed
 */
static inline void * sa_realloc_array(
		void * restrict original_pointer, size_t elements_amount, size_t element_size,
		bool is_size_valid_pointer[static restrict 1]
	)
{
	assert_m( original_pointer != NULL,"No pointer for realloc found" );

	size_t total_bytes = sa_check_array_bounds( elements_amount, element_size );

	if(	total_bytes == 0 ) {
		*is_size_valid_pointer = false;
		return NULL;
	}

	*is_size_valid_pointer = true;
	return realloc( original_pointer, total_bytes );
}

/* Function:
 * safe version of realloc with nullification of a new data with array bounds checking
 *
 * Precondition:
 * original_pointer				- valid pointer to an allocated memory block
 * nullification_from_element	- must be less or equal elements_amount_new
 * elements_amount_new			- non-zero
 * element_size					- non-zero
 * is_size_valid_pointer		- is not a NULL,
 *								 doesn't alias the memory pointed to by original_pointer
 *
 * Parameters:
 * original_pointer				- original memory pointer
 * nullification_from_element	- element to start nullification from
 * elements_amount_new			- desired amount of elements
 * element_size					- size of each element
 * is_size_valid_pointer		- output flag indicating whether size is valid
 *
 * Returns:
 * pointer						- allocation successful
 * NULL							- invalid size or reallocation attempt failed
 */
static inline void * sa_recalloc_array(
		void * restrict original_pointer, size_t nullification_from_element,
		size_t elements_amount_new, size_t element_size,
		bool is_size_valid_pointer[static restrict 1]
	)
{
	assert_m( original_pointer != NULL, "No pointer for recalloc found" );

	size_t total_bytes;
	if(	nullification_from_element > elements_amount_new ||
		(total_bytes = sa_check_array_bounds(elements_amount_new, element_size)) == 0 ) {
		*is_size_valid_pointer = false;
		return NULL;
	}

	*is_size_valid_pointer = true;
	void * pointer_new = realloc( original_pointer, total_bytes );

	if(	pointer_new == NULL )
		return NULL;

	if(	elements_amount_new > nullification_from_element ) {
		char * pointer_to_clean_from = (char *)
			pointer_new + (nullification_from_element * element_size);

		memset(
			pointer_to_clean_from,
			0,
			(elements_amount_new - nullification_from_element) * element_size
		);
	}

	return pointer_new;
}

/* Function:
 * validate the allocation size
 *
 * Precondition:
 * elements_amount	- non-zero
 * element_size		- non-zero
 *
 * Parameters:
 * elements_amount	- amount of elements
 * element_size		- size of each element
 *
 * Returns:
 * non-zero			- allocation size
 * zero				- incorrect arguments
 */
static inline size_t sa_check_array_bounds(size_t elements_amount, size_t element_size) {
	size_t total_bytes;
	if( assert_check_m(
			elements_amount != 0, "Amount of elements for allocation shouldn't be zero"
		) == false ||
		assert_check_m(
			element_size != 0, "Element size shouldn't be zero, it's a divider"
		) == false ||
		sa_ovf_mul_size_t(elements_amount, element_size, &total_bytes) == true )
		return 0;

	return total_bytes;
}

#endif /* ELEISON_SCEL_C_UTILITIES_SAFE_ALLOC_H */
