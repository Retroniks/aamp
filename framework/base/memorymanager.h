// ----------------------------------------------------------------
// File: memory.h
//
// Copyright (C) Markus Buretorp, Per Jonsson
// ----------------------------------------------------------------

#ifndef FRAMEWORK_MEMORYMANAGER
#define FRAMEWORK_MEMORYMANAGER

#include "base.h"

#undef new
#undef delete

namespace NFramework
{
	namespace NMemoryManager
	{
#ifdef CONF_DEBUG
		int	  	GetNumBlocks();
		int 	GetHeapSize();
		bool  	ValidateBlocks();
		void  	DumpBlocks();
#else
		inline int		GetNumBlocks() { return 0; } 
		inline int		GetHeapSize() { return 0; }
		inline bool 	ValidateBlocks() { return true; }
		inline void 	DumpBlocks() { }
#endif
	}
}


#ifdef CONF_DEBUG
	void *operator new		(uint Size, const char *pFile, int Line) throw();
	void *operator new []	(uint Size, const char *pFile, int Line) throw();

	void operator delete	(void *pPtr);
	void operator delete []	(void *pPtr);

	#define new new(__FILE__, __LINE__)
#endif

#endif
