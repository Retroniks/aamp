// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: memorymanager.h
//
// Copyright (C) Markus Buretorp, Per Jonsson
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#ifndef FRAMEWORK_BASEINCLUDE
#error "Included from base.h only"
#endif

#include <new>

namespace NFramework
{
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Class:		CMemoryHeap
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	class CMemoryHeap
	{
	public:
		CMemoryHeap(int nMegaBytes);
		~CMemoryHeap();

		// Allocates a memory chunk
		void* Alloc(int nBytes);
		// Free memory allocated with Alloc
		void Free(void *);
		// Check for corruptions, memory overruns etc
		bool Check();

	private:
	};

	namespace NMemoryManager
	{
		struct SMemoryStats
		{
			uint32		m_HeapSize;
			uint32		m_NumAllocations;
		};

#ifdef F_ENABLE_MEMDEBUG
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
//inline void* operator new			(size_t Size, void *pPtr)						{ return pPtr; }
//inline void* operator new []		(size_t Size, void *pPtr)						{ return pPtr; }

#ifdef F_ENABLE_MEMDEBUG
#ifndef F_PERMIT_NEW_OPERATOR
	inline void* operator new		(size_t Size)									{ F_BREAKPOINT; return 0x0; } // !!! Use 'FNew' not 'new' !!!
	inline void* operator new []	(size_t Size)									{ F_BREAKPOINT; return 0x0; } // !!! Use 'FNew' not 'new' !!!
#endif

	void* operator new				(size_t Size, const char *pFile, int Line);
	void* operator new []			(size_t Size, const char *pFile, int Line);

	void operator delete			(void *pPtr);
	void operator delete []			(void *pPtr);

	#undef							new
	#undef							delete

	#define FNew					new (__FILE__, __LINE__)
	#define FPlacementNew			new
	#define FDelete					delete

#else

	#define FNew					new
	#define FPlacementNew			new
	#define FDelete					delete

#endif
