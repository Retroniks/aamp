// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: system.cpp
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#include <ctime>
#include <framework/base/base.h>
#include <framework/base/file.h>
#include <framework/base/filepath.h>
#include <framework/base/tracelog.h>
#include "system.h"

#include <sdk/glew/glew.h>
#include <sdk/glfw/include/GL/glfw.h>

F_STATICASSERT(sizeof(fp32) == 4);
F_STATICASSERT(sizeof(fp64) == 8);
F_STATICASSERT(sizeof(int8) == 1);
F_STATICASSERT(sizeof(int16) == 2);
F_STATICASSERT(sizeof(int32) == 4);
F_STATICASSERT(sizeof(int64) == 8);
F_STATICASSERT(sizeof(uint8) == 1);
F_STATICASSERT(sizeof(uint16) == 2);
F_STATICASSERT(sizeof(uint32) == 4);
F_STATICASSERT(sizeof(uint64) == 8);
F_STATICASSERT(sizeof(pint) == sizeof(void*));
F_STATICASSERT(sizeof(puint) == sizeof(void*));

FSignal0 FSignalContext::ms_AbortSignal;

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		SSystemInit
// Description: Initializes the framework core
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
struct SSystemInit
{
	SSystemInit()
	{
		// Initialize glfw
		glfwInit();

		// Initialize system backend
		FSystemInitilize();

		// Initialize memory manager
		NMemoryManager::Initialize();
	}

	~SSystemInit()
	{
		FSystemFinalize();

		NMemoryManager::DumpAllocations();
		NMemoryManager::Finalize();

		glfwCloseWindow();
		glfwTerminate();
	}
};

#ifdef F_COMPILER_CL
#pragma warning(disable : 4073)
#pragma init_seg(lib)
SSystemInit g_SystemInit;
#else
SSystemInit g_SystemInit __attribute__ ((init_priority (101)));
#endif

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	FGetNumProcessors
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
int FGetNumProcessors()
{
	// #ifdef F_COMPILER_CL
	// 	int CPUInfo[4];
	// 	__cpuid(CPUInfo, 1);
	// 	return (CPUInfo[1] >> 16) & 0x7F;
	// #else
	return glfwGetNumberOfProcessors();
	//#endif
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	FGetLocalTime
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FGetLocalTime(int& rHour, int& rMin, int& rSec)
{
	time_t t;
	tm* tinfo;

	time(&t);
	tinfo = localtime(&t);

	rHour = tinfo->tm_hour;
	rMin = tinfo->tm_min;
	rSec = tinfo->tm_sec;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	FGetLocalDate
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FGetLocalDate(int& rYear, int& rMonth, int& rDay)
{
	time_t t;
	tm* tinfo;

	time(&t);
	tinfo = localtime(&t);

	rYear = tinfo->tm_year;
	rMonth = tinfo->tm_mon;
	rDay = tinfo->tm_mday;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	FGetTime32
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
fp32 FGetTime32()
{
	return (fp32)glfwGetTime();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	FGetTime64
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
fp64 FGetTime64()
{
	return (fp64)glfwGetTime();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	FFileExist
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool FFileExist(const FString& Filename)
{
	FFileReader FileReader;
	return FileReader.Open(Filename);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnFile
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FFileCollector::OnFile(const FFilePath& ParentDirectory, const char* pName)
{
	if (m_bAbsolute)
	{
		FFilePath Path = ParentDirectory;
		Path.Concat(pName);
		m_Files.PushBack(Path);
	}
	else
		m_Files.PushBack(pName);
}
