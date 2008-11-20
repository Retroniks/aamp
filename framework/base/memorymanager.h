// ----------------------------------------------------------------
// File: memory.h
//
// Copyright (C) Markus Buretorp, Per Jonsson
// ----------------------------------------------------------------

#ifndef FRAMEWORK_MEMORYMANAGER
#define FRAMEWORK_MEMORYMANAGER

#include "base.h"

namespace NFramework
{
	namespace NMemoryManager
	{
#ifdef ENABLE_MEMORY_MANAGER
		void			Initialize();
		void			Finalize();
		void 			GetMemoryInfo(int &rAllocations, int &rHeapSize);
		int  			DumpMemoryBlocks();
		bool			ValidateMemoryBlocks();
#else
		inline void		Initialize() { }
		inline void		Finalize() { }
		inline void		GetMemoryInfo(int &rAllocations, int &rHeapSize) { rAllocations = rHeapSize = 0; }
		inline int	 	DumpMemoryBlocks() { return 0; }
		inline bool 	ValidateMemoryBlocks() { return true; }
#endif
	}
}

#ifdef ENABLE_MEMORY_MANAGER
	void* operator new		(size_t Size, const char *pFile, int Line);
	void* operator new []	(size_t Size, const char *pFile, int Line);

	void operator delete	(void *pPtr);
	void operator delete []	(void *pPtr);

	#undef new
	#undef delete
	#define new new(__FILE__, __LINE__)

#else

	// Define inplace new operators
//	inline void* operator new	(size_t Size, void *pPtr) { return pPtr; }
//	inline void* operator new [](size_t Size, void *pPtr) { return pPtr; }
#include <new>

#endif

#endif
