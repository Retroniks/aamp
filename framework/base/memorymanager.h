// ----------------------------------------------------------------
// File: memorymanager.h
//
// Copyright (C) Markus Buretorp, Per Jonsson
// ----------------------------------------------------------------

#ifndef FRAMEWORK_BASE_INCLUDE
#error "Included via base.h"
#endif

//#define ENABLE_MEMORY_MANAGER

namespace NFramework
{
	namespace NMemoryManager
	{
		struct SMemoryStats
		{
			uint32		m_HeapSize;
			uint32		m_NumAllocations;
		};

#ifdef ENABLE_MEMORY_MANAGER
		void			Initialize();
		void			Finalize();
		void 			GetMemoryStats(SMemoryStats &rStats);
		int  			DumpAllocations();
		bool			ValidateMemory();
#else
		inline void		Initialize() { }
		inline void		Finalize() { }
		inline void		GetMemoryStats(int &rAllocations, int &rHeapSize) { rAllocations = rHeapSize = 0; }
		inline int	 	DumpAllocations() { return 0; }
		inline bool 	ValidateMemory() { return true; }
#endif
	}
}

// Define operators
inline void* operator new	(size_t Size, void *pPtr) { return pPtr; }
inline void* operator new [](size_t Size, void *pPtr) { return pPtr; }

#ifdef ENABLE_MEMORY_MANAGER
	void* operator new		(size_t Size, const char *pFile, int Line);
	void* operator new []	(size_t Size, const char *pFile, int Line);

	void operator delete	(void *pPtr);
	void operator delete []	(void *pPtr);

	#undef new
	#undef delete
	#define new new(__FILE__, __LINE__)
#endif
