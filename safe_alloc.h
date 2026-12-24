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

#	include <stdint.h> /* uint_least8_t	*/
#	include <stddef.h> /* size_t		*/
#	include <stdlib.h> /* malloc		*/
#	include <stdbool.h>/* bool			*/

enum sa_result_status {
	SA_RESULT_SUCCESS			= 0,
	SA_RESULT_INVALID_ARGUMENT	= 1,
	SA_RESULT_OVERFLOW			= 2,
	SA_RESULT_ALLOCATION_FAILURE= 3,
	SA_RESULT_AMOUNT			= 4
};

struct SA_Result_Bounds_Check {
	size_t			size;
	uint_least8_t	status;
};

struct SA_Result_Allocation {
	void			* pointer;
	uint_least8_t	status;
};

static inline struct SA_Result_Bounds_Check sa_array_bounds_check(size_t elements_amount, size_t element_size);

/* Function:
 * safe version of malloc with array bounds checking
 *
 * Preconditions:
 * elements_amount	- non-zero
 * element_size		- non-zero
 *
 * Parameters:
 * elements_amount	- desired amount of elements
 * element_size		- size of each element
 *
 * Returns:
 * .pointer			- pointer to allocated memory on SA_RESULT_SUCCESS, otherwise NULL
 * .status			-
 *		1. SA_RESULT_SUCCESS
 *		2. SA_RESULT_INVALID_ARGUMENT
 *		3. SA_RESULT_OVERFLOW
 *		4. SA_RESULT_ALLOCATION_FAILURE
 */
static inline struct SA_Result_Allocation sa_malloc_array(
		size_t elements_amount, size_t element_size
	)
{
	struct SA_Result_Bounds_Check check = sa_array_bounds_check(elements_amount, element_size);
	if(	check.status != SA_RESULT_SUCCESS )
		return (struct SA_Result_Allocation) {
			.pointer= NULL,
			.status	= check.status
		};

	void * result_pointer = malloc(check.size);

	return (struct SA_Result_Allocation) {
		.pointer= result_pointer,
		.status	= result_pointer != NULL
			? SA_RESULT_SUCCESS
			: SA_RESULT_ALLOCATION_FAILURE
	};
}

/* Function:
 * safe version of calloc with guaranteed array bounds checking
 *
 * Preconditions:
 * elements_amount	- non-zero
 * element_size		- non-zero
 *
 * Parameters:
 * elements_amount	- desired amount of elements
 * element_size		- size of each element
 *
 * Returns:
 * .pointer			- pointer to allocated memory on SA_RESULT_SUCCESS, otherwise NULL
 * .status			-
 *		1. SA_RESULT_SUCCESS
 *		2. SA_RESULT_INVALID_ARGUMENT
 *		3. SA_RESULT_OVERFLOW
 *		4. SA_RESULT_ALLOCATION_FAILURE
 */
static inline struct SA_Result_Allocation sa_calloc_array(
		size_t elements_amount, size_t element_size
	)
{
	struct SA_Result_Bounds_Check check = sa_array_bounds_check(elements_amount, element_size);
	if(	check.status != SA_RESULT_SUCCESS )
		return (struct SA_Result_Allocation) {
			.pointer= NULL,
			.status	= check.status
		};

	void * result_pointer = calloc(elements_amount, element_size);

	return (struct SA_Result_Allocation) {
		.pointer= result_pointer,
		.status	= result_pointer != NULL
			? SA_RESULT_SUCCESS
			: SA_RESULT_ALLOCATION_FAILURE
	};
}

/* Function:
 * safe version of realloc with array bounds checking
 *
 * Preconditions:
 * original_pointer			- valid pointer to an allocated memory block
 * elements_amount			- non-zero
 * element_size				- non-zero
 *
 * Parameters:
 * original_pointer			- original memory pointer
 * elements_amount			- desired amount of elements
 * element_size				- size of each element
 *
 * Returns:
 * .pointer					- new memory block on SA_RESULT_SUCCESS, otherwise original_pointer
 * .status					-
 *		1. SA_RESULT_SUCCESS
 *		2. SA_RESULT_INVALID_ARGUMENT
 *		3. SA_RESULT_OVERFLOW
 *		4. SA_RESULT_ALLOCATION_FAILURE
 */
static inline struct SA_Result_Allocation sa_realloc_array(
		void * restrict original_pointer, size_t elements_amount, size_t element_size
	)
{
	assert_m( original_pointer != NULL, "No pointer for realloc found" );

	struct SA_Result_Bounds_Check check = sa_array_bounds_check(elements_amount, element_size);
	if(	check.status != SA_RESULT_SUCCESS )
		return (struct SA_Result_Allocation) {
			.pointer= original_pointer,
			.status	= check.status
		};

	void * result_pointer = realloc(original_pointer, check.size);

	return (struct SA_Result_Allocation) {
		.pointer= result_pointer != NULL ? result_pointer : original_pointer,
		.status	= result_pointer != NULL ? SA_RESULT_SUCCESS : SA_RESULT_ALLOCATION_FAILURE
	};
}

/* Function:
 * safe version of realloc with nullification of a specified data with array bounds checking
 *
 * Preconditions:
 * original_pointer				- valid pointer to an allocated memory block
 * nullification_from_element	- must be less or equal elements_amount_new
 * elements_amount_new			- non-zero
 * element_size					- non-zero
 *
 * Parameters:
 * original_pointer				- original memory pointer
 * nullification_from_element	- element to start nullification from
 * elements_amount_new			- desired amount of elements
 * element_size					- size of each element
 *
 * Returns:
 * .pointer						- new memory block on SA_RESULT_SUCCESS, otherwise original_pointer
 * .status						-
 *		1. SA_RESULT_SUCCESS
 *		2. SA_RESULT_INVALID_ARGUMENT
 *		3. SA_RESULT_OVERFLOW
 *		4. SA_RESULT_ALLOCATION_FAILURE
 */
static inline struct SA_Result_Allocation sa_recalloc_array(
		void * restrict original_pointer, size_t nullification_from_element,
		size_t elements_amount_new, size_t element_size
	)
{
	assert_m( original_pointer != NULL, "No pointer for recalloc found" );

	if(	nullification_from_element > elements_amount_new )
		return (struct SA_Result_Allocation) {
			.pointer= original_pointer,
			.status	= SA_RESULT_INVALID_ARGUMENT
		};

	struct SA_Result_Bounds_Check check = sa_array_bounds_check(elements_amount_new, element_size);
	if(	check.status != SA_RESULT_SUCCESS )
		return (struct SA_Result_Allocation) {
			.pointer= original_pointer,
			.status	= check.status
		};

	void * result_pointer = realloc(original_pointer, check.size);

	if(	result_pointer == NULL )
		return (struct SA_Result_Allocation) {
			.pointer= original_pointer,
			.status	= SA_RESULT_ALLOCATION_FAILURE
		};

	if(	elements_amount_new > nullification_from_element ) {
		unsigned char * pointer_to_clean_from = (unsigned char *)
			result_pointer + (nullification_from_element * element_size);

		memset(
			(void *) pointer_to_clean_from,
			0,
			(elements_amount_new - nullification_from_element) * element_size
		);
	}

	return (struct SA_Result_Allocation) {
		.pointer= result_pointer,
		.status	= SA_RESULT_SUCCESS
	};
}

/* Function:
 * validate the allocation size
 *
 * Preconditions:
 * elements_amount	- non-zero
 * element_size		- non-zero
 *
 * Parameters:
 * elements_amount	- amount of elements
 * element_size		- size of each element
 *
 * Returns:
 * .size			- total size on SA_RESULT_SUCCESS, 0 otherwise
 * .status			-
 *		1. SA_RESULT_SUCCESS
 *		2. SA_RESULT_INVALID_ARGUMENT
 *		3. SA_RESULT_OVERFLOW
 */
static inline struct SA_Result_Bounds_Check sa_array_bounds_check(
		size_t elements_amount, size_t element_size
	)
{
	if(	assert_check_m(
			elements_amount != 0, "Amount of elements for allocation shouldn't be zero"
		) == false ||
		assert_check_m(
			element_size != 0, "Element size shouldn't be zero, it's a divider"
		) == false )
		return (struct SA_Result_Bounds_Check) {
			.size	= 0,
			.status	= SA_RESULT_INVALID_ARGUMENT
		};

	size_t total_bytes;
	if(	sa_ovf_mul_size_t(elements_amount, element_size, &total_bytes) == true )
		return (struct SA_Result_Bounds_Check) {
			.size	= 0,
			.status	= SA_RESULT_OVERFLOW
		};

	return (struct SA_Result_Bounds_Check) {
		.size	= total_bytes,
		.status	= SA_RESULT_SUCCESS
	};
}

#endif /* ELEISON_SCEL_C_UTILITIES_SAFE_ALLOC_H */
