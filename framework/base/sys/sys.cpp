// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: sys.cpp
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#include <ctime>
#include <framework/base/io/file.h>
#include <framework/base/adt/path.h>
#include <framework/base/tracelog.h>
#include "sys.h"

#include <sdk/glew/glew.h>
#include <sdk/glfw/include/GL/glfw.h>

F_ASSERT_STATIC(sizeof(fp32) == 4);
F_ASSERT_STATIC(sizeof(fp64) == 8);
F_ASSERT_STATIC(sizeof(int8) == 1);
F_ASSERT_STATIC(sizeof(int16) == 2);
F_ASSERT_STATIC(sizeof(int32) == 4);
F_ASSERT_STATIC(sizeof(int64) == 8);
F_ASSERT_STATIC(sizeof(uint8) == 1);
F_ASSERT_STATIC(sizeof(uint16) == 2);
F_ASSERT_STATIC(sizeof(uint32) == 4);
F_ASSERT_STATIC(sizeof(uint64) == 8);
F_ASSERT_STATIC(sizeof(pint) == sizeof(void*));
F_ASSERT_STATIC(sizeof(puint) == sizeof(void*));

#ifdef F_COMPILER_CL
#	pragma warning(disable : 4073)
#	pragma init_seg(lib)
	static FSystem g_System;
#else
	static FSystem g_System __attribute__ ((init_priority (101)));
#endif

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	FSystemMessage
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
FSystemMessage::FSystemMessage(int32 Msg, int32 Param0 /*= 0*/, int32 Param1 /*= 0*/, int32 Param2 /*= 0*/)
{
	m_Type = Msg;
	m_Param[0] = Param0;
	m_Param[1] = Param1;
	m_Param[2] = Param2;
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	FSubsystem
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
FSubsystem::FSubsystem()
{
	m_pSystem = &FSystem::GetInstance();
	m_pSystem->AddSubsystem(this);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	~FSubsystem
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
FSubsystem::~FSubsystem()
{
	m_pSystem->RemoveSubsystem(this);
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	FSystem
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
FSystem::FSystem()
{
	// Initialize glfw
	glfwInit();

	// Initialize memory manager
	NMemoryManager::Initialize();

	// Initialize target system
	PlatformInitialize();

	// Manually create mutex after system initialization
	FPlacementNew (&m_MessageMutex) FMutex;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	~FSystem
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
FSystem::~FSystem()
{
	PlatformFinalize();

	NMemoryManager::DumpAllocations();
	NMemoryManager::Finalize();

	// Terminate glfw
	glfwCloseWindow();
	glfwTerminate();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	AddSubsystem
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FSystem::AddSubsystem(FSubsystem* pSubsystem)
{
	F_ASSERT(m_Subsystems.Find(pSubsystem) == -1);
	m_Subsystems.PushBack(pSubsystem);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	RemoveSubsystem
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FSystem::RemoveSubsystem(FSubsystem* pSubsystem)
{
	m_Subsystems.RemoveSwap(pSubsystem);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	BroadcastMessage
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FSystem::BroadcastMessage(const FSystemMessage& Msg)
{
	FMutexLock Lock(m_MessageMutex);

	for (int i = 0; i < m_Subsystems.GetSize(); i++)
		m_Subsystems[i]->OnSystemMessage(Msg);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Update
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FSystem::Update(const FStepInfo& StepInfo)
{
	for (int i = 0; i < m_Subsystems.GetSize(); i++)
		m_Subsystems[i]->OnSystemUpdate(StepInfo);
}


// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	GetInstance
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
FSystem& FSystem::GetInstance()
{
	return g_System;
}


// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	ThreadSleep
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FSystem::ThreadSleep(fp32 Seconds)
{
	glfwSleep(Seconds);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	ThreadYield
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FSystem::ThreadYield()
{
	glfwSleep(0); // FIXME: Not a proper solution
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	ThreadGetID
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
int FSystem::ThreadGetID()
{
	return glfwGetThreadID();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	GetTime32
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
fp32 FSystem::GetTime32()
{
	return (fp32)glfwGetTime();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	GetTime64
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
fp64 FSystem::GetTime64()
{
	return (fp64)glfwGetTime();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	GetLocalTime
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FSystem::GetLocalTime(int& rHour, int& rMin, int& rSec)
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
// Function:	GetLocalDate
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FSystem::GetLocalDate(int& rYear, int& rMonth, int& rDay)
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
// Function:	FileExist
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool FSystem::FileExist(const FString& Filename)
{
	FFileReader FileReader;
	return FileReader.Open(Filename);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	OnFile
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
void FFileCollector::OnFile(const FPath& ParentDirectory, const char* pName)
{
	if (m_bAbsolute)
	{
		FPath Path = ParentDirectory;
		Path.Concat(pName);
		m_Files.PushBack(Path);
	}
	else
		m_Files.PushBack(pName);
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	FGetSystem
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
FSystem* FGetSystem()
{
	return &g_System;
}
