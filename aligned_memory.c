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

#include "aligned_memory.h"

#include "assert_m.h"		/* assert_m							*/
#include "safe_round.h"		/* sa_ovf_round_up_size_t			*/
#include "safe_alloc.h"		/* sa_check_array_bounds			*/
#include "preprocessor.h"	/* PP_STANDARD_C_IS_IN_RANGE_KNOWN	*/
#include "safe_addition.h"	/* sa_ovf_add_size_t				*/

#include <string.h>		/* memcpy	*/

#include <stddef.h>		/* size_t	*/
#include <stdint.h>		/* SIZE_MAX	*/
#include <stdbool.h>	/* bool		*/

#if(defined AM_FORCE_WINDOWS + defined AM_FORCE_POSIX + defined AM_FORCE_C11 +\
	defined AM_FORCE_FALLBACK) > 1
#	error "Multiple AM_FORCE_* macros defined. Please select only one backend."
#endif

/* Logic to choose the alignment backend
 *
 * Available backends and its usage (in order of preferences unless forces):
 *	- AM_BACKEND_WINDOWS	: _aligned_offset_malloc, _aligned_offset_realloc, _aligned_free
 *								(requires _WIN32)
 *	- AM_BACKEND_POSIX		: posix_memalign (requires _POSIX_C_SOURCE >= 200112L, C99)
 *	- AM_BACKEND_STANDARD	: aligned_alloc (requires C11, not available on Windows)
 *	- AM_BACKEND_FALLBACK	: malloc with manual alignment calculation (requires C99)
 */
#ifdef AM_FORCE_WINDOWS
#	if !defined _WIN32
#		error "Windows memory alignment solution isn't available, remove AM_FORCE_WINDOWS flag"
#	endif
#	define AM_BACKEND_WINDOWS
#elif defined AM_FORCE_POSIX
#	if defined _MSC_VER || defined _WIN32 ||\
	!defined _POSIX_C_SOURCE || (_POSIX_C_SOURCE + 0L) < 200112L
#		error "POSIX memory alignment solution isn't available, remove AM_FORCE_POSIX flag"
#	endif
#	define AM_BACKEND_POSIX
#elif defined AM_FORCE_C11
#	if defined _MSC_VER || defined _WIN32\
	|| PP_STANDARD_C_IS_IN_RANGE_KNOWN(PP_STANDARD_C_1989_OR_1990, PP_STANDARD_C_1999)\
	|| PP_STANDARD_C_CURRENT == PP_STANDARD_C_UNKNOWN
#		error "Standard C memory alignment solution isn't available, remove AM_FORCE_C11 flag"
#	endif
#	define AM_BACKEND_STANDARD
#elif defined AM_FORCE_FALLBACK
#	define AM_BACKEND_FALLBACK
#elif defined _WIN32
#	define AM_BACKEND_WINDOWS
#elif defined _POSIX_C_SOURCE && (_POSIX_C_SOURCE + 0L) >= 200112L
#	define AM_BACKEND_POSIX
#elif !defined _MSC_VER && PP_STANDARD_C_IS_IN_RANGE_KNOWN(PP_STANDARD_C_2011, PP_STANDARD_C_2023)
#	define AM_BACKEND_STANDARD
#else
#	define AM_BACKEND_FALLBACK
#endif/* AM_FORCE_POSIX */

/* AM_BACKEND_FALLBACK requires uintptr to perform pointer arithmetic */
#ifdef AM_BACKEND_FALLBACK
#	ifndef UINTPTR_MAX
#		error "No aligned allocation method available"
#	endif /* UINTPTR_MAX */
#	ifndef AM_HAVE_LINEAR_ADDRESS_SPACE_AND_UINTPTR_T_ARITHMETIC
#		error "AM_BACKEND_FALLBACK requires AM_HAVE_LINEAR_ADDRESS_SPACE_AND_UINTPTR_T_ARITHMETIC"\
		" to be defined"
#	elif AM_HAVE_LINEAR_ADDRESS_SPACE_AND_UINTPTR_T_ARITHMETIC != 1
#		error "AM_BACKEND_FALLBACK requires a linear address space with uintptr_t arithmetic "\
		"compitable with byte address arithmetic"
#	endif
#endif /* AM_BACKEND_FALLBACK */

/* corresponding include */
#if defined AM_BACKEND_WINDOWS
#	include <malloc.h>		/*	_aligned_offset_malloc	*/
#else
#	include <stdlib.h>		/*	malloc					*/
#endif /* AM_BACKEND_WINDOWS */

/* Power-of-two pointer size check;
 * disable using AM_ALLOW_NON_POWER_OF_TWO_ALIGNMENT for AM_BACKEND_FALLBACK
 */
#ifdef AM_ALLOW_NON_POWER_OF_TWO_ALIGNMENT
#	if defined AM_BACKEND_STANDARD || defined AM_BACKEND_POSIX || defined AM_BACKEND_WINDOWS
#		error "POSIX, Windows and standard C require power of two alignment; try AM_FORCE_FALLBACK"
#	endif
#	define AM_ALIGN_BITWISE 0
#else
#	if defined AM_BACKEND_POSIX
static_assert_m(
	(sizeof(void *) & (sizeof(void *) - (size_t) 1)) == (size_t) 0,
	"The size of a pointer must be a power of two"
);
#	endif /* AM_BACKEND_POSIX */
#	define AM_ALIGN_BITWISE 1
#endif

/* Metadata structure, holds information needed to free or reallocate,
 * stored right before user-visible pointer
 */
#if defined AM_NO_REALLOC && defined AM_BACKEND_WINDOWS
#	define AM_HAS_HEADER	0
#	define AM_HEADER_SIZE	0
#else /* AM_NO_REALLOC, AM_BACKEND_WINDOWS */
struct AM_Alignment_Header_Info {
#	ifndef AM_BACKEND_WINDOWS
#		if !defined AM_BACKEND_STANDARD && !defined AM_BACKEND_POSIX || defined AM_NO_REALLOC
	void	* raw_memory_pointer;		/* pointer to release by corresponding free function*/
#			define	AM_HAS_RAW_MEMORY_POINTER			1
#		else
#			define	AM_HAS_RAW_MEMORY_POINTER			0
#		endif /* AM_BACKEND_STANDARD, AM_BACKEND_POSIX, AM_NO_REALLOC */
#		ifndef AM_NO_REALLOC
	size_t	user_memory_allocated_size;	/* size requested by the caller						*/
#			define	AM_HAS_USER_MEMORY_ALLOCATED_SIZE	1
#		else
#			define	AM_HAS_USER_MEMORY_ALLOCATED_SIZE	0
#		endif /* AM_NO_REALLOC */
#	else /* AM_BACKEND_WINDOWS */
#		define		AM_HAS_RAW_MEMORY_POINTER			0
#		define		AM_HAS_USER_MEMORY_ALLOCATED_SIZE	0
#	endif /* AM_BACKEND_WINDOWS */
#	ifndef AM_NO_REALLOC
	size_t	alignment;					/* requested alignment								*/
#		define		AM_HAS_ALIGNMENT					1
#	else
#		define		AM_HAS_ALIGNMENT					0
#	endif /* AM_NO_REALLOC */
};
#	define			AM_HAS_HEADER						1
#	define AM_HEADER_SIZE sizeof(struct AM_Alignment_Header_Info)
#endif /* AM_NO_REALLOC, AM_BACKEND_WINDOWS */

static void * am_aligned_malloc_finish(void * restrict result_pointer, void * restrict raw_memory_pointer, size_t alignment, size_t size);
static inline void * am_set_flag_return_pointer(bool flag_storage_pointer[static restrict 1], bool flag_to_set, void * restrict pointer);

/* Function: am_aligned_realloc_<BACKEND>
 * reallocate aligned memory block
 *
 * Preconditions:
 * original_pointer		- must be previously allocated with am_aligned_malloc
 * size_new				- must be positive
 * alignment			- must be positive
 *
 * Parameters:
 * original_pointer		- existing aligned memory block
 * size_old				- size of existing memory block (POSIX & STANDARD & FALLBACK)
 * size_new				- desired size of memory block
 * alignment			- address alignment
 * raw_memory_pointer	- original memory block pointer (FALLBACK)
 *
 * Returns:
 * pointer				- reallocation successful
 * NULL					- invalid arguments or allocation attempt failed
 */

/* Function: am_aligned_malloc_validate_<BACKEND>
 * validate allocation arguments and calculate allocation size
 *
 * Preconditions:
 * alignment								- must be positive
 * size										- must be positive
 * size_to_allocate_pointer					- isn't NULL
 * header_information_size_aligned_pointer	- isn't NULL (POSIX & STANDARD)
 *
 * Parameters:
 * alignment								- address alignment
 * size										- memory size to allocate
 * size_to_allocate_pointer					- output allocation size
 * header_information_size_aligned_pointer	- output aligned header size (POSIX & STANDARD)
 *
 * Returns:
 * true										- valid arguments
 * false									- invalid arguments
 */

/* Function: am_aligned_malloc_<BACKEND>
 * allocate aligned memory block
 *
 * Preconditions:
 * alignment					- must be positive
 * size							- must be positive
 * are_arguments_valid_pointer	- isn't NULL
 *
 * Parameters:
 * alignment					- address alignment
 * size							- memory size to allocate
 * are_arguments_valid_pointer	- output incorrect arguments flag
 *
 * Returns:
 * pointer						- allocation successful
 * NULL							- invalid arguments or allocation attempt failed
 */

/* Function: am_aligned_allocation_<BACKEND>
 * allocate memory block using selected backend
 *
 * Preconditions:
 * alignment						- must be positive
 * size_to_allocate					- must be positive
 * out_raw_memory_pointer			- isn't NULL
 *
 * Parameters:
 * alignment						- address alignment
 * size_to_allocate					- total size of memory block
 * header_information_size_aligned	- aligned header size (POSIX & STANDARD)
 * out_raw_memory_pointer			- output original memory block pointer
 *
 * Returns:
 * pointer							- allocation successful
 * NULL								- failed
 */

#ifndef AM_NO_REALLOC
static void * am_aligned_realloc_private(void * restrict original_pointer, size_t size_new);
#	if defined AM_BACKEND_POSIX || defined AM_BACKEND_STANDARD
static void * am_aligned_realloc_copy_STANDARD_POSIX(void * restrict original_pointer, size_t size_old, size_t size_new, size_t alignment, void * restrict raw_memory_pointer_new, void * restrict new_pointer);
#	endif /* AM_BACKEND_POSIX || AM_BACKEND_STANDARD */
#endif

#if AM_HAS_HEADER == 1
static void am_aligned_header_write(void * restrict result_pointer, void * restrict raw_memory_pointer, size_t alignment, size_t size);
#endif

#ifdef AM_BACKEND_STANDARD
static inline bool am_aligned_malloc_validate_STANDARD(size_t alignment, size_t size, size_t * restrict size_to_allocate_pointer, size_t * restrict header_information_size_aligned_pointer);
static void * am_aligned_malloc_STANDARD(size_t alignment, size_t size, bool are_arguments_valid_pointer[static restrict 1]);
static void * am_aligned_allocation_STANDARD(size_t alignment, size_t size_to_allocate, size_t header_information_size_aligned, void * restrict * restrict out_raw_memory_pointer);
#	ifndef AM_NO_REALLOC
static void * am_aligned_realloc_STANDARD(void * restrict original_pointer, size_t size_old, size_t size_new, size_t alignment);
#	endif
#endif

#ifdef AM_BACKEND_FALLBACK
static inline bool am_aligned_malloc_validate_FALLBACK(size_t alignment, size_t size, size_t * restrict size_to_allocate_pointer);
static void * am_aligned_malloc_FALLBACK(size_t alignment, size_t size, bool are_arguments_valid_pointer[static restrict 1]);
static void * am_aligned_allocation_FALLBACK(size_t alignment, size_t size_to_allocate, void * restrict * restrict out_raw_memory_pointer);
static void * am_aligned_align_pointer_FALLBACK(unsigned char * restrict raw_memory_pointer, uintptr_t alignment);
#	ifndef AM_NO_REALLOC
static void * am_aligned_realloc_FALLBACK(void * original_pointer, void * raw_memory_pointer, size_t size_old, size_t size_new, size_t alignment);
#	endif
#endif

#ifdef AM_BACKEND_POSIX
static inline bool am_aligned_malloc_validate_POSIX(size_t alignment, size_t size, size_t * restrict size_to_allocate_pointer, size_t * restrict header_information_size_aligned_pointer);
static void * am_aligned_malloc_POSIX(size_t alignment, size_t size, bool are_arguments_valid_pointer[static restrict 1]);
static void * am_aligned_allocation_POSIX(size_t alignment, size_t size_to_allocate, size_t header_information_size_aligned, void * restrict * restrict out_raw_memory_pointer);
#	ifndef AM_NO_REALLOC
static void * am_aligned_realloc_POSIX(void * restrict original_pointer, size_t size_old, size_t size_new, size_t alignment);
#	endif
#endif

#ifdef AM_BACKEND_WINDOWS
static inline bool am_aligned_malloc_validate_WINDOWS(size_t alignment, size_t size, size_t * restrict size_to_allocate_pointer);
static void * am_aligned_malloc_WINDOWS(size_t alignment, size_t size, bool are_arguments_valid_pointer[static restrict 1]);
static void * am_aligned_allocation_WINDOWS(size_t alignment, size_t size_to_allocate, void * restrict * restrict out_raw_memory_pointer);
#	ifndef AM_NO_REALLOC
static void * am_aligned_realloc_WINDOWS(void * restrict original_pointer, size_t size_new, size_t alignment);
#	endif
#endif

#ifndef AM_NO_CALLOC
void * am_aligned_calloc(
		size_t alignment, size_t elements_amount, size_t element_size,
		bool are_arguments_valid_pointer[static restrict 1]
	)
{
	size_t total_bytes = sa_check_array_bounds( elements_amount, element_size );

	if(	total_bytes == 0 ) {
		*are_arguments_valid_pointer = false;
		return NULL;
	}

	void * result_pointer = am_aligned_malloc(alignment, total_bytes, are_arguments_valid_pointer);
	if(	result_pointer != NULL )
		memset(result_pointer, 0, total_bytes);

	return result_pointer;
}

#	ifndef AM_NO_REALLOC
void * am_aligned_recalloc(
		void * restrict original_pointer, size_t nullification_from_byte, size_t size_new,
		bool are_arguments_valid_pointer[static restrict 1]
	)
{
	void * result_pointer = am_aligned_realloc(
		original_pointer, size_new, are_arguments_valid_pointer
	);

	if(	result_pointer != NULL && size_new > nullification_from_byte )
		memset(
			(unsigned char *) result_pointer + nullification_from_byte,
			0,
			size_new - nullification_from_byte
		);

	return result_pointer;
}

void * am_aligned_recalloc_array(
		void * restrict original_pointer, size_t nullification_from_element,
		size_t elements_amount, size_t element_size,
		bool are_arguments_valid_pointer[static restrict 1]
	)
{
	size_t total_bytes;
	if(	nullification_from_element > elements_amount ||
		(total_bytes = sa_check_array_bounds(elements_amount, element_size)) == 0 )
		return am_set_flag_return_pointer(are_arguments_valid_pointer, false, NULL);

	return am_aligned_recalloc(
		original_pointer, nullification_from_element * element_size, total_bytes,
		are_arguments_valid_pointer
	);
}
#	endif /* AM_NO_REALLOC */
#endif /* AM_NO_CALLOC */

#ifndef AM_NO_REALLOC
void * am_aligned_realloc(
		void * restrict original_pointer, size_t size_new,
		bool are_arguments_valid_pointer[static restrict 1]
	)
{
	if(	assert_check_m(
			original_pointer != NULL, "No memory block found for reallocation"
		) == false ||
		assert_check_m(
			size_new != 0, "Reallocation to a zero size is not available"
		) == false )
		return am_set_flag_return_pointer(are_arguments_valid_pointer, false, NULL);

	*are_arguments_valid_pointer = true;

	return am_aligned_realloc_private(original_pointer, size_new);
}

#	if defined AM_BACKEND_POSIX || defined AM_BACKEND_STANDARD

/* Function:
 * copy existing data to a newly allocated aligned memory block and free original memory
 *
 * Preconditions:
 * original_pointer			- must reference a valid memory block
 * size_old					- must be positive
 * size_new					- must be positive
 *
 * Parameters:
 * original_pointer			- existing aligned memory block
 * size_old					- size of existing memory block
 * size_new					- desired size
 * alignment				- address alignment
 * raw_memory_pointer_new	- original pointer of a new memory block
 * new_pointer				- newly allocated aligned memory block
 *
 * Returns:
 * pointer					- new memory block information written
 * NULL						- no new memory block
 */
static void * am_aligned_realloc_copy_STANDARD_POSIX(
		void * restrict original_pointer, size_t size_old, size_t size_new, size_t alignment,
		void * restrict raw_memory_pointer_new, void * restrict new_pointer
	)
{
	if(	new_pointer == NULL )
		return NULL;

	new_pointer = am_aligned_malloc_finish(
		new_pointer, raw_memory_pointer_new, alignment, size_new
	);

	memcpy(
		new_pointer,
		original_pointer,
		(size_old > size_new) ? size_new : size_old
	);

	am_aligned_free(original_pointer);

	return new_pointer;
}
#endif /* AM_BACKEND_POSIX || AM_BACKEND_STANDARD */

#	ifdef AM_BACKEND_WINDOWS
static void * am_aligned_realloc_WINDOWS(
		void * restrict original_pointer, size_t size_new, size_t alignment
	)
{
	assert_m(original_pointer	!= NULL,"No memory pointer found"					);
	assert_m(size_new			> 0,	"No allocation size found"					);
	assert_m(alignment			> 0,	"Alignment is a divider and can not be zero");

	assert_mf(
		(alignment & (alignment - 1)) == 0,
		"Alignment must be a power of two for windows backend (alignment: %zu)", alignment
	);

	size_t size_to_allocate;
	if(	sa_ovf_add_size_t( size_new, AM_HEADER_SIZE, &size_to_allocate ) == true )
		return NULL;

	assert_m(AM_HEADER_SIZE < size_to_allocate, "Header offset must be less than allocation size");

	void * raw_memory_pointer_new = _aligned_offset_realloc(
		(unsigned char *) original_pointer - AM_HEADER_SIZE, size_to_allocate, alignment,
		AM_HEADER_SIZE
	);
	if(	raw_memory_pointer_new == NULL )
		return NULL;

	struct AM_Alignment_Header_Info header_new = { .alignment = alignment };
	memcpy(
		raw_memory_pointer_new,
		&header_new,
		AM_HEADER_SIZE
	);

	return (void *) ((unsigned char *) raw_memory_pointer_new + AM_HEADER_SIZE );
}

#	elif defined AM_BACKEND_STANDARD
static void * am_aligned_realloc_STANDARD(
		void * restrict original_pointer, size_t size_old, size_t size_new, size_t alignment
	)
{
	assert_m(original_pointer	!= NULL,"No memory pointer found"					);
	assert_m(size_new			> 0,	"No allocation size found"					);
	assert_m(size_old			> 0,	"No reallocation size found"				);
	assert_m(alignment			> 0,	"Alignment is a divider and can not be zero");

	size_t size_to_allocate, header_information_size_aligned;
	if(	am_aligned_malloc_validate_STANDARD(
			alignment, size_new, &size_to_allocate, &header_information_size_aligned
		) == false )
		return NULL;

	void* raw_memory_pointer_new = NULL,
		* new_pointer = am_aligned_allocation_STANDARD(
		alignment, size_to_allocate, header_information_size_aligned, &raw_memory_pointer_new
	);

	return am_aligned_realloc_copy_STANDARD_POSIX(
		original_pointer, size_old, size_new, alignment, raw_memory_pointer_new, new_pointer
	);
}

#	elif defined AM_BACKEND_POSIX
static void * am_aligned_realloc_POSIX(
		void * restrict original_pointer, size_t size_old, size_t size_new, size_t alignment
	)
{
	assert_m(original_pointer	!= NULL,"No memory pointer found"					);
	assert_m(size_new			> 0,	"No allocation size found"					);
	assert_m(size_old			> 0,	"No reallocation size found"				);
	assert_m(alignment			> 0,	"Alignment is a divider and can not be zero");

	size_t size_to_allocate, header_information_size_aligned;
	if(	am_aligned_malloc_validate_POSIX(
			alignment, size_new, &size_to_allocate, &header_information_size_aligned
		) == false )
		return NULL;

	void* raw_memory_pointer_new = NULL,
		* new_pointer = am_aligned_allocation_POSIX(
		alignment, size_to_allocate, header_information_size_aligned, &raw_memory_pointer_new
	);

	return am_aligned_realloc_copy_STANDARD_POSIX(
		original_pointer, size_old, size_new, alignment, raw_memory_pointer_new, new_pointer
	);
}

#	elif defined AM_BACKEND_FALLBACK
static void * am_aligned_realloc_FALLBACK(
		void * original_pointer, void * raw_memory_pointer, size_t size_old, size_t size_new,
		size_t alignment
	)
{
	assert_m(original_pointer	!= NULL,"No memory pointer found"					);
	assert_m(raw_memory_pointer	!= NULL,"No raw memory pointer found"				);
	assert_m(size_new			> 0,	"No allocation size found"					);
	assert_m(size_old			> 0,	"No reallocation size found"				);
	assert_m(alignment			> 0,	"Alignment is a divider and can not be zero");

	size_t size_to_allocate;
	if(	am_aligned_malloc_validate_FALLBACK(alignment, size_new, &size_to_allocate) == false )
		return NULL;

	size_t offset_old = (size_t) ((uintptr_t) original_pointer - (uintptr_t) raw_memory_pointer);

	void * raw_memory_pointer_new = realloc(raw_memory_pointer, size_to_allocate);
	if(	raw_memory_pointer_new == NULL )
		return NULL;

	void * result_pointer = am_aligned_align_pointer_FALLBACK(
		(unsigned char *) raw_memory_pointer_new, (uintptr_t) alignment
	);

	if(	result_pointer != (void *) ((unsigned char *) raw_memory_pointer_new + offset_old) )
		memmove(
			result_pointer,
			(void *) ((unsigned char *) raw_memory_pointer_new + offset_old),
			(size_old < size_new) ? size_old : size_new
		);

	am_aligned_header_write(result_pointer, raw_memory_pointer_new, alignment, size_new);

	return result_pointer;
}

#	else
#		error "No AM_BACKEND_* macro found"
#	endif

void * am_aligned_realloc_array(
		void * restrict original_pointer, size_t elements_amount, size_t element_size,
		bool are_arguments_valid_pointer[static restrict 1]
	)
{
	size_t total_bytes;
	if(	assert_check_m(
			original_pointer != NULL, "No memory block found for reallocation"
		) == false ||
		(total_bytes = sa_check_array_bounds(
			elements_amount, element_size)
		) == 0 )
		return am_set_flag_return_pointer(are_arguments_valid_pointer, false, NULL);

	*are_arguments_valid_pointer = true;

	return am_aligned_realloc_private(original_pointer, total_bytes);
}

static void * am_aligned_realloc_private(void * restrict original_pointer, size_t size_new) {
	assert_m(original_pointer	!= NULL,"No memory pointer found"					);
	assert_m(size_new			> 0,	"No allocation size found"					);

	struct AM_Alignment_Header_Info header_old;
	memcpy(
		&header_old,
		(unsigned char *) original_pointer - AM_HEADER_SIZE,
		AM_HEADER_SIZE
	);

#	ifdef AM_BACKEND_WINDOWS

	return am_aligned_realloc_WINDOWS(original_pointer, size_new, header_old.alignment);

#	elif defined AM_BACKEND_POSIX

	return am_aligned_realloc_POSIX(
		original_pointer, header_old.user_memory_allocated_size, size_new, header_old.alignment
	);

#	elif defined AM_BACKEND_STANDARD

	return am_aligned_realloc_STANDARD(
		original_pointer, header_old.user_memory_allocated_size, size_new, header_old.alignment
	);

#	elif defined AM_BACKEND_FALLBACK

	return am_aligned_realloc_FALLBACK(
		original_pointer, header_old.raw_memory_pointer, header_old.user_memory_allocated_size,
		size_new, header_old.alignment
	);

#	else
#		error "No AM_BACKEND_* macro found"
#	endif
}
#endif /* AM_NO_REALLOC */

void am_aligned_free(void * restrict buffer_pointer) {
	if(	assert_check_m(buffer_pointer != NULL, "No memory block to free found") == false )
		return;

#ifdef AM_BACKEND_WINDOWS

	_aligned_free((unsigned char *) buffer_pointer - AM_HEADER_SIZE );

#else

	struct AM_Alignment_Header_Info header;
	memcpy(
		&header,
		(unsigned char *) buffer_pointer - AM_HEADER_SIZE,
		AM_HEADER_SIZE
	);

#	if AM_HAS_ALIGNMENT == 1 && (defined AM_BACKEND_STANDARD || defined AM_BACKEND_POSIX)

	/* overflow isn't possible because its backed on same logic within an allocation function */
	const size_t original_pointer_offset =
		(AM_HEADER_SIZE + header.alignment - 1) & ~(size_t)(header.alignment - 1);
	free((unsigned char *) buffer_pointer - original_pointer_offset );

#	else /* AM_BACKEND_FALLBACK, AM_NO_REALLOC */

	free( header.raw_memory_pointer );

#	endif /* AM_BACKEND_STANDARD, AM_BACKEND_POSIX */

#endif /* AM_BACKEND_WINDOWS */
}

void * am_aligned_malloc_array(
		size_t alignment, size_t elements_amount, size_t element_size,
		bool are_arguments_valid_pointer[static restrict 1]
	)
{
	size_t total_bytes = sa_check_array_bounds( elements_amount, element_size );

	if(	total_bytes == 0 ) {
		*are_arguments_valid_pointer = false;
		return NULL;
	}

	return am_aligned_malloc(alignment, total_bytes, are_arguments_valid_pointer);
}

#ifdef AM_BACKEND_WINDOWS
static inline bool am_aligned_malloc_validate_WINDOWS(
		size_t alignment, size_t size, size_t * restrict size_to_allocate_pointer
	)
{
	assert_m(alignment					> 0,	"Alignment is a divider and can not be zero");
	assert_m(size_to_allocate_pointer	!= NULL,"No allocation size storage found"			);

	return
		( assert_check_mf(
			(alignment & (alignment - 1)) == 0,
			"Alignment must be a power of two for windows backend (alignment: %zu)", alignment
		) == false ||
		sa_ovf_add_size_t(
			size, AM_HEADER_SIZE, size_to_allocate_pointer
		) == true )
		? false
		: true;
}

static void * am_aligned_malloc_WINDOWS(
		size_t alignment, size_t size, bool are_arguments_valid_pointer[static restrict 1]
	)
{
	assert_m(alignment > 0, "Alignment is a divider and can not be zero");

	size_t size_to_allocate;
	if(	am_aligned_malloc_validate_WINDOWS(alignment, size, &size_to_allocate) == false )
		return am_set_flag_return_pointer(are_arguments_valid_pointer, false, NULL);

	void* raw_memory_pointer = NULL,
		* result_pointer = am_aligned_allocation_WINDOWS(
		alignment, size_to_allocate, &raw_memory_pointer
	);

	*are_arguments_valid_pointer = true;

	return am_aligned_malloc_finish(result_pointer, raw_memory_pointer, alignment, size);
}

static void * am_aligned_allocation_WINDOWS(
		size_t alignment, size_t size_to_allocate,
		void * restrict * restrict out_raw_memory_pointer
	)
{
	assert_m(out_raw_memory_pointer	!= NULL,	"No memory pointer to save specified"			);
	assert_m(size_to_allocate		> 0,		"No allocation size found"						);
	assert_m(alignment				> 0,		"Alignment is a divider and can not be zero"	);
	assert_m(AM_HEADER_SIZE < size_to_allocate,"Header offset must be less than allocation size");

	assert_mf(
		(alignment & (alignment - 1)) == 0,
		"Alignment must be a power of two for windows backend (alignment: %zu)", alignment
	);

	void * raw_memory_pointer = _aligned_offset_malloc(
		size_to_allocate, alignment, AM_HEADER_SIZE
	);

	if(	raw_memory_pointer == NULL )
		return NULL;

	*out_raw_memory_pointer = raw_memory_pointer;

	return (void *) ((char *) raw_memory_pointer + AM_HEADER_SIZE);
}
#endif /* AM_BACKEND_WINDOWS */

#ifdef AM_BACKEND_POSIX
static inline bool am_aligned_malloc_validate_POSIX(
		size_t alignment, size_t size, size_t * restrict size_to_allocate_pointer,
		size_t * restrict header_information_size_aligned_pointer
	)
{
	assert_m(alignment > 0, "Alignment is a divider and can not be zero" );
	assert_m(size_to_allocate_pointer				!= NULL, "No allocation size storage found" );
	assert_m(header_information_size_aligned_pointer!= NULL, "No allocation size storage found" );

	return
		( assert_check_mf(
			(alignment & (alignment - 1)) == 0,
			"Alignment must be a power of two for POSIX backend (alignment: %zu)", alignment
		) == false ||
		assert_check_mf(
			alignment % sizeof(void *) == 0,
			"Alignment must be a multiple of size of pointer (alignment: %zu)", alignment
		) == false ||
		sa_ovf_round_up_size_t(
			AM_HEADER_SIZE, alignment, header_information_size_aligned_pointer
		) == true ||
		sa_ovf_add_size_t(
			size, *header_information_size_aligned_pointer, size_to_allocate_pointer
		) == true )
		? false
		: true;
}

static void * am_aligned_malloc_POSIX(
		size_t alignment, size_t size, bool are_arguments_valid_pointer[static restrict 1]
	)
{
	assert_m(alignment > 0, "Alignment is a divider and can not be zero" );

	size_t size_to_allocate, header_information_size_aligned;
	if(	am_aligned_malloc_validate_POSIX(
			alignment, size, &size_to_allocate, &header_information_size_aligned
		) == false )
		return am_set_flag_return_pointer(are_arguments_valid_pointer, false, NULL);

	void* raw_memory_pointer = NULL,
		* result_pointer = am_aligned_allocation_POSIX(
		alignment, size_to_allocate, header_information_size_aligned, &raw_memory_pointer
	);

	*are_arguments_valid_pointer = true;

	return am_aligned_malloc_finish(result_pointer, raw_memory_pointer, alignment, size);
}

static void * am_aligned_allocation_POSIX(
		size_t alignment, size_t size_to_allocate, size_t header_information_size_aligned,
		void * restrict * restrict out_raw_memory_pointer
	)
{
	assert_m(out_raw_memory_pointer	!= NULL,"No memory pointer to save specified"		);
	assert_m(size_to_allocate		> 0,	"No allocation size found"					);
	assert_m(alignment				> 0,	"Alignment is a divider and can not be zero");

	assert_mf(
		(alignment & (alignment - 1)) == 0,
		"Alignment must be a power of two for POSIX backend (alignment: %zu)", alignment
	);
	assert_mf(
		alignment % sizeof(void *) == 0,
		"Alignment must be a multiple of size of pointer (alignment: %zu)", alignment
	);

	void * raw_memory_pointer = NULL;
	if(	posix_memalign(&raw_memory_pointer, alignment, size_to_allocate ) != 0 )
		return NULL;

	*out_raw_memory_pointer = raw_memory_pointer;

	return (void *) ((char *) raw_memory_pointer + header_information_size_aligned);
}
#endif /* AM_BACKEND_POSIX */

#ifdef AM_BACKEND_FALLBACK
static inline bool am_aligned_malloc_validate_FALLBACK(
		size_t alignment, size_t size, size_t * restrict size_to_allocate_pointer
	)
{
	assert_m(alignment					> 0,		"Alignment is a divider and can not be zero");
	assert_m(size_to_allocate_pointer	!= NULL,	"No allocation size storage found"			);

	size_t header_information_size_aligned;

	return (
#	if AM_ALIGN_BITWISE == 1
		assert_check_mf(
			(alignment & (alignment - 1)) == 0,
			"Alignment must be a power of two for fallback backend (alignment: %zu)", alignment
		) == false ||
#	endif
		assert_check_mf(
			(size_t) (uintptr_t) alignment == alignment,
			"Alignment must be representable by uintptr_t (alignment: %zu)", alignment
		) == false ||
		sa_ovf_add_size_t(
			alignment - 1, AM_HEADER_SIZE, &header_information_size_aligned
		) == true ||
		sa_ovf_add_size_t(
			header_information_size_aligned, size, size_to_allocate_pointer
		) == true )
		? false
		: true;
}

static void * am_aligned_malloc_FALLBACK(
		size_t alignment, size_t size, bool are_arguments_valid_pointer[static restrict 1]
	)
{
	assert_m(alignment > 0, "Alignment is a divider and can not be zero" );

	size_t size_to_allocate;
	if(	am_aligned_malloc_validate_FALLBACK(alignment, size, &size_to_allocate) == false )
		return am_set_flag_return_pointer(are_arguments_valid_pointer, false, NULL);

	void* raw_memory_pointer = NULL,
		* result_pointer = am_aligned_allocation_FALLBACK(
		alignment, size_to_allocate, &raw_memory_pointer
	);

	*are_arguments_valid_pointer = true;

	return am_aligned_malloc_finish(result_pointer, raw_memory_pointer, alignment, size);
}

static void * am_aligned_allocation_FALLBACK(
		size_t alignment, size_t size_to_allocate,
		void * restrict * restrict out_raw_memory_pointer
	)
{
	assert_m(out_raw_memory_pointer	!= NULL,"No memory pointer to save specified"		);
	assert_m(size_to_allocate		> 0,	"No allocation size found"					);
	assert_m(alignment				> 0,	"Alignment is a divider and can not be zero");

	void * raw_memory_pointer = malloc(size_to_allocate);
	if(	raw_memory_pointer == NULL )
		return NULL;

	*out_raw_memory_pointer = raw_memory_pointer;

	return am_aligned_align_pointer_FALLBACK(
		(unsigned char *) raw_memory_pointer, (uintptr_t) alignment
	);
}

static void * am_aligned_align_pointer_FALLBACK(
		unsigned char * restrict raw_memory_pointer, uintptr_t alignment
	)
{
	assert_m(alignment			> 0,	"Alignment is a divider and can not be zero");
	assert_m(raw_memory_pointer	!= NULL,"No raw memory pointer found"				);

	uintptr_t address = (uintptr_t) (raw_memory_pointer + AM_HEADER_SIZE);

#	if AM_ALIGN_BITWISE == 1

	assert_mf(
		(alignment & (alignment - 1)) == 0,
		"Alignment must be a power of two for fallback backend (alignment: %zu)", alignment
	);

	uintptr_t padding = ((uintptr_t) 0 - address) & (alignment - 1);

#	else

	uintptr_t remainder = address % alignment;
	uintptr_t padding = (remainder != 0)
		? alignment - remainder
		: 0;

#	endif

	return (raw_memory_pointer + AM_HEADER_SIZE) + (size_t) padding;
}
#endif /* AM_BACKEND_FALLBACK */

#ifdef AM_BACKEND_STANDARD
static inline bool am_aligned_malloc_validate_STANDARD(
		size_t alignment, size_t size, size_t * restrict size_to_allocate_pointer,
		size_t * restrict header_information_size_aligned_pointer
	)
{
	assert_m(alignment > 0, "Alignment is a divider and can not be zero" );
	assert_m(size_to_allocate_pointer				!= NULL, "No allocation size storage found" );
	assert_m(header_information_size_aligned_pointer!= NULL, "No allocation size storage found" );

	return
		( assert_check_mf(
			(alignment & (alignment - 1)) == 0,
			"Alignment must be a power of two for standard backend (alignment: %zu)", alignment
		) == false ||
		sa_ovf_round_up_size_t(
			AM_HEADER_SIZE, alignment, header_information_size_aligned_pointer
		) == true ||
		sa_ovf_add_size_t(
			size, *header_information_size_aligned_pointer, size_to_allocate_pointer
		) == true
#	if PP_STANDARD_C_CURRENT == PP_STANDARD_C_2011 ||\
		PP_STANDARD_C_CURRENT == PP_STANDARD_C_UNKNOWN
		|| sa_ovf_round_up_size_t(
			*size_to_allocate_pointer, alignment, size_to_allocate_pointer
		) == true
#	endif
		)
		? false
		: true;
}

static void * am_aligned_malloc_STANDARD(
		size_t alignment, size_t size, bool are_arguments_valid_pointer[static restrict 1]
	)
{
	assert_m(alignment > 0, "Alignment is a divider and can not be zero" );

	size_t size_to_allocate, header_information_size_aligned;
	if(	am_aligned_malloc_validate_STANDARD(
			alignment, size, &size_to_allocate, &header_information_size_aligned
		) == false )
		return am_set_flag_return_pointer(are_arguments_valid_pointer, false, NULL);

	*are_arguments_valid_pointer = true;

	void* raw_memory_pointer = NULL,
		* result_pointer = am_aligned_allocation_STANDARD(
		alignment, size_to_allocate, header_information_size_aligned, &raw_memory_pointer
	);

	return am_aligned_malloc_finish(result_pointer, raw_memory_pointer, alignment, size);
}

static void * am_aligned_allocation_STANDARD(
		size_t alignment, size_t size_to_allocate, size_t header_information_size_aligned,
		void * restrict * restrict out_raw_memory_pointer
	)
{
	assert_m(out_raw_memory_pointer	!= NULL,"No memory pointer to save specified"		);
	assert_m(size_to_allocate		> 0,	"No allocation size found"					);
	assert_m(alignment				> 0,	"Alignment is a divider and can not be zero");

	void * raw_memory_pointer = aligned_alloc(alignment, size_to_allocate);
	if(	raw_memory_pointer == NULL )
		return NULL;

	*out_raw_memory_pointer = raw_memory_pointer;
	return (void *) ((char *) raw_memory_pointer + header_information_size_aligned);
}
#endif /* AM_BACKEND_STANDARD */

void * am_aligned_malloc(
		size_t alignment, size_t size, bool are_arguments_valid_pointer[static restrict 1]
	)
{
	if(	assert_check_m(size != 0, "Amount of bytes for allocation shouldn't be zero") == false ||
		assert_check_m(alignment != 0, "Alignment shouldn't be zero, it's a divider") == false )
		return am_set_flag_return_pointer(are_arguments_valid_pointer, false, NULL);

#ifdef AM_BACKEND_STANDARD
	return am_aligned_malloc_STANDARD(alignment, size, are_arguments_valid_pointer);
#elif defined AM_BACKEND_FALLBACK
	return am_aligned_malloc_FALLBACK(alignment, size, are_arguments_valid_pointer);
#elif defined AM_BACKEND_POSIX
	return am_aligned_malloc_POSIX(alignment, size, are_arguments_valid_pointer);
#elif defined AM_BACKEND_WINDOWS
	return am_aligned_malloc_WINDOWS(alignment, size, are_arguments_valid_pointer);
#else
#	error "No AM_BACKEND_* macro found"
#endif
}

static inline void * am_set_flag_return_pointer(
		bool flag_storage_pointer[static restrict 1], bool flag_to_set, void * restrict pointer
	)
{
	*flag_storage_pointer = flag_to_set;

	return pointer;
}

/* Function:
 * write allocation information to a header
 *
 * Precondition:
 * raw_memory_pointer	- shouldn't be NULL if result_pointer isn't NULL
 *
 * Parameters:
 * result_pointer		- aligned memory block pointer
 * raw_memory_pointer	- original memory block pointer
 * alignment			- address alignment
 * size					- size of memory block
 *
 * Returns:
 * pointer				- header data written
 * NULL					- no aligned memory block found
 */
static void * am_aligned_malloc_finish(
		void * restrict result_pointer, void * restrict raw_memory_pointer, size_t alignment,
		size_t size
	)
{
	if(	result_pointer == NULL )
		return NULL;

	assert_m(
		raw_memory_pointer != NULL, "If there is a result pointer there must be and a raw pointer"
	);

#if AM_HAS_HEADER == 1
	am_aligned_header_write(result_pointer, raw_memory_pointer, alignment, size);
#endif /* AM_HAS_HEADER == 1 */

#if defined(UINTPTR_MAX) && defined(AM_HAVE_LINEAR_ADDRESS_SPACE_AND_UINTPTR_T_ARITHMETIC) &&\
	AM_HAVE_LINEAR_ADDRESS_SPACE_AND_UINTPTR_T_ARITHMETIC == 1
	assert_m(
		( (uintptr_t)result_pointer % alignment) == 0,
		"Computed aligned address is not aligned"
	);
#endif /* UINTPTR_MAX */

	return result_pointer;
}

#if AM_HAS_HEADER == 1
/* Function:
 * write allocation information to a header
 *
 * Precondition:
 * result_pointer		- isn't NULL
 *
 * Parameters:
 * result_pointer		- aligned memory block pointer
 * raw_memory_pointer	- original memory block pointer
 * alignment			- address alignment
 * size					- size of memory block
 */
static void am_aligned_header_write(
		void * restrict result_pointer, void * restrict raw_memory_pointer, size_t alignment,
		size_t size
	)
{
	assert_m(result_pointer != NULL, "No storage to data to found");

	struct AM_Alignment_Header_Info header;

#	if AM_HAS_RAW_MEMORY_POINTER			== 1
	header.raw_memory_pointer			= raw_memory_pointer;
#	else
	(void) raw_memory_pointer;
#	endif

#	if AM_HAS_USER_MEMORY_ALLOCATED_SIZE	== 1
	header.user_memory_allocated_size	= size;
#	else
	(void) size;
#	endif

#	if AM_HAS_ALIGNMENT						== 1
	header.alignment					= alignment;
#	else
	(void) alignment;
#	endif

	memcpy(
		(unsigned char *) result_pointer - AM_HEADER_SIZE,
		&header,
		AM_HEADER_SIZE
	);
}
#endif /* AM_HAS_HEADER == 1 */
