/*
**	Command & Conquer Generals Zero Hour(tm)
**	Copyright 2025 Electronic Arts Inc.
**
**	This program is free software: you can redistribute it and/or modify
**	it under the terms of the GNU General Public License as published by
**	the Free Software Foundation, either version 3 of the License, or
**	(at your option) any later version.
**
**	This program is distributed in the hope that it will be useful,
**	but WITHOUT ANY WARRANTY; without even the implied warranty of
**	MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
**	GNU General Public License for more details.
**
**	You should have received a copy of the GNU General Public License
**	along with this program.  If not, see <http://www.gnu.org/licenses/>.
*/

/***********************************************************************************************
 ***              C O N F I D E N T I A L  ---  W E S T W O O D  S T U D I O S               ***
 ***********************************************************************************************
 *                                                                                             *
 *                 Project Name : WWLib                                                        *
 *                                                                                             *
 *                     $Archive:: /Commando/Code/wwlib/mempool.h                              $*
 *                                                                                             *
 *                       Author:: Greg Hjelstrom                                               *
 *                                                                                             *
 *                     $Modtime:: 9/26/01 3:11p                                               $*
 *                                                                                             *
 *                    $Revision:: 9                                                           $*
 *                                                                                             *
 * - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - */

#pragma once

#include "bittype.h"
#include "WWDebug/wwdebug.h"
#include "mutex.h"
#include <new>
#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <stddef.h>



// [local-build x64 patch] Dec-2026: Helpers for the guarded pool destructor below.
// Canonical 64-bit addresses: bits 63..48 must all equal bit 47. The atexit pool
// destructor has been observed reading non-canonical garbage from BlockListHead.
inline bool WWPool_IsCanonicalPointer(const void *pointer)
{
	uintptr_t value = (uintptr_t)pointer;
	return (value >> 47) == 0 || (value >> 47) == 0x1FFFFull;
}

// Dumps the bytes around the pool static so the corrupting writer can be
// identified from the address via the .map file, then gives up (leak) instead
// of crashing a fully finished game.
inline void WWPool_ReportCorruptPointer(const void *pool, const char *fieldName, const void *badPointer)
{
	FILE *file = fopen("zh-pool-corrupt.log", "a");
	if (file == nullptr) {
		return;
	}
	fprintf(file, "pool %p: %s = %p is corrupt at exit; leaking remaining blocks\n", pool, fieldName, badPointer);
	const unsigned char *base = (const unsigned char *)pool - 64;
	for (int row = 0; row < 8; ++row) {
		fprintf(file, "  %p:", (const void *)(base + row * 16));
		for (int i = 0; i < 16; ++i) {
			fprintf(file, " %02X", base[row * 16 + i]);
		}
		fprintf(file, "\n");
	}
	fclose(file);
}



/**********************************************************************************************
** ObjectPoolClass
**
** This class is designed to allocate blocks of objects of type T and then dole them out
** to you individually.  The motivation for it is the situation where you are allocating
** and freeing lots of little objects directly off the heap.  Through the use of this
** class, far fewer allocations will be actually made.
**
** Example Usage:
**
** ObjectPoolClass<ListNodeClass,256>  NodePool;
** ListNodeClass * node = NodePool.Allocate_Object();
** NodePool.Free_Object(node);
**
**********************************************************************************************/
template<class T,int BLOCK_SIZE = 64>
class ObjectPoolClass
{
public:

	ObjectPoolClass();
	~ObjectPoolClass();

	T *		Allocate_Object();
	void		Free_Object(T * obj);

	T *		Allocate_Object_Memory();
	void		Free_Object_Memory(T * obj);

protected:

	T	*		FreeListHead;
	void *	BlockListHead;	// [local-build x64 patch] was uint32* (32-bit pointer arithmetic)
	int		FreeObjectCount;
	int		TotalObjectCount;
	FastCriticalSectionClass ObjectPoolCS;

};



/**********************************************************************************************
** AutoPoolClass
**
** This class is designed to be derived from in order to give your class built-in
** object pool behavior.  The new and delete operators for your class will call
** to the internal ObjectPoolClass for fast allocation and de-allocation.  This
** is very well suited to being the base class for a list node class for example.
**
** Notes:
** - The array forms of new and delete are not supported
** - You must define the instance of the static object pool (Allocator)
** - You can't derive a class from a class that is derived from AutoPoolClass
**   because its size won't match but it will try to use the same pool...
**
** Example Usage:
** --------------
**
** ListNode.h:
** class ListNodeClass : public AutoPoolClass<ListNodeClass,256>
** {
**		ListNodeClass *	Next;
**		void *				Data;
** };
**
** ListNode.cpp:
** DEFINE_AUTO_POOL(ListNodeClass);
**
** function do_stuff() {
**		ListNodeClass * node = new ListNodeClass;
**		delete node;
** }
**
**********************************************************************************************/
template<class T, int BLOCK_SIZE = 64>
class AutoPoolClass
{
public:

	static void *	operator new(size_t size);
	static void		operator delete(void * memory);

private:

	// not implemented
	static void *	operator new [] (size_t size);
	static void		operator delete[] (void * memory);

	// This must be staticly declared by user
	static ObjectPoolClass<T,BLOCK_SIZE>	Allocator;

};

/*
** DEFINE_AUTO_POOL(T,BLOCKSIZE)
** Macro to declare the allocator for your class.  Put this in the cpp file for
** the class.
*/
#if defined(_MSC_VER) && _MSC_VER < 1300
#define DEFINE_AUTO_POOL(T,BLOCKSIZE) \
ObjectPoolClass<T,BLOCKSIZE> AutoPoolClass<T,BLOCKSIZE>::Allocator;
#else
#define DEFINE_AUTO_POOL(T,BLOCKSIZE) \
template<>\
ObjectPoolClass<T,BLOCKSIZE> AutoPoolClass<T,BLOCKSIZE>::Allocator = {}
#endif


template<class T,int BLOCK_SIZE>
ObjectPoolClass<T,BLOCK_SIZE>::ObjectPoolClass() :
	FreeListHead(nullptr),
	BlockListHead(nullptr),
	FreeObjectCount(0),
	TotalObjectCount(0)
{
}

template<class T,int BLOCK_SIZE>
ObjectPoolClass<T,BLOCK_SIZE>::~ObjectPoolClass()
{
	// assert that the user gave back all of the memory he was using
	WWASSERT(FreeObjectCount == TotalObjectCount);

	// [local-build x64 patch] Dec-2026: This destructor runs from the CRT atexit
	// table AFTER WinMain has returned. On the x64 build we observed the
	// BlockListHead static holding a NON-CANONICAL garbage pointer at that stage
	// (corrupted during atexit teardown by an as-yet-unidentified writer), which
	// crashed the process with 0xC0000005 while walking the block list. All of
	// this memory is returned to the OS at process termination anyway, so every
	// pointer is validated before use; on corruption we log the bytes around the
	// pool static and intentionally leak the remaining blocks instead of
	// crashing a fully finished game.
	int block_count = 0;
	while (BlockListHead != nullptr) {
		void * block = BlockListHead;
		if (!WWPool_IsCanonicalPointer(block)) {
			WWPool_ReportCorruptPointer(this, "BlockListHead", block);
			break;
		}
		// The stored block header is a full pointer (8 bytes on x64); read it as such.
		void * next_block = *(void **)block;
		if (next_block != nullptr && !WWPool_IsCanonicalPointer(next_block)) {
			WWPool_ReportCorruptPointer(this, "next_block", next_block);
			break;
		}
		::operator delete(block);
		BlockListHead = next_block;
		block_count++;
	}
	WWASSERT(block_count == TotalObjectCount / BLOCK_SIZE);
}



// If there are no free objects, another block of objects will be allocated.
template<class T,int BLOCK_SIZE>
T * ObjectPoolClass<T,BLOCK_SIZE>::Allocate_Object()
{
	// allocate memory for the object
	T * obj = Allocate_Object_Memory();

	// construct the object in-place
	return new (obj) T;
}

template<class T,int BLOCK_SIZE>
void ObjectPoolClass<T,BLOCK_SIZE>::Free_Object(T * obj)
{
	// destruct the object
	obj->T::~T();

	// release the memory
	Free_Object_Memory(obj);
}

template<class T,int BLOCK_SIZE>
T * ObjectPoolClass<T,BLOCK_SIZE>::Allocate_Object_Memory()
{
	FastCriticalSectionClass::LockClass lock(ObjectPoolCS);

	if ( FreeListHead == nullptr ) {

		// No free objects, allocate another block
		void * tmp_block_head = BlockListHead;
		BlockListHead = ::operator new( sizeof(T) * BLOCK_SIZE + sizeof(void *));
		// Link this block into the block list
		*(void **)BlockListHead = tmp_block_head;

		// Link the objects in the block into the free object list
		// [local-build x64 patch] Dec-2026: was "(T*)(BlockListHead + 1)" with a
		// uint32* head — on 64-bit that advanced only 4 bytes, so the objects
		// overlapped the upper half of the 8-byte block header. Every pool block's
		// "next" pointer got corrupted by object data and the atexit pool destructor
		// crashed the process inside the heap (0xC0000005 after WinMain returned).
		// Objects must start after the full sizeof(void*) header.
		FreeListHead = (T*)((char *)BlockListHead + sizeof(void *));
		for ( int i = 0; i < BLOCK_SIZE; i++ ) {
			*(T**)(&(FreeListHead[i])) = &(FreeListHead[i+1]);	// link up the elements
		}
		*(T**)(&(FreeListHead[BLOCK_SIZE-1])) = nullptr;				// Mark the end

		FreeObjectCount += BLOCK_SIZE;
		TotalObjectCount += BLOCK_SIZE;
	}

	T * obj = FreeListHead;						// Get the next free object
	FreeListHead = *(T**)(FreeListHead);	// Bump the Head
	FreeObjectCount--;

	return obj;
}


template<class T,int BLOCK_SIZE>
void ObjectPoolClass<T,BLOCK_SIZE>::Free_Object_Memory(T * obj)
{
	FastCriticalSectionClass::LockClass lock(ObjectPoolCS);

	WWASSERT(obj != nullptr);
	*(T**)(obj) = FreeListHead;		// Link to the Head
	FreeListHead = obj;					// Set the Head
	FreeObjectCount++;
}


template<class T, int BLOCK_SIZE>
void * AutoPoolClass<T,BLOCK_SIZE>::operator new( size_t size )
{
	WWASSERT(size == sizeof(T));
	return (void *)(Allocator.Allocate_Object_Memory());
}


template<class T, int BLOCK_SIZE>
void AutoPoolClass<T,BLOCK_SIZE>::operator delete( void * memory )
{
	if ( memory == nullptr ) return;
	Allocator.Free_Object_Memory((T*)memory);
}
