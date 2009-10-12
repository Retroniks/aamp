// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: system.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#ifndef FRAMEWORK_SYSTEM
#define FRAMEWORK_SYSTEM

#include "base.h"
#include "signal.h"

namespace NFramework
{
	enum
	{
		SYS_MUTEX_INVALID	= 0,
		SYS_THREAD_INVALID	= -1
	};

	typedef pint MutexT;
	typedef pint ThreadT;

	// ----------------------------------------------------------------
	// System initialization

	// Initialize the platform
	void Sys_Initialize();
	// Finalize the platform
	void Sys_Finalize();

	// ----------------------------------------------------------------
	// Operating System

	// Returns the elapsed time since program start in 32-bit precision
	fp32 OS_GetTime32();
	// Returns the elapsed time since program start in 64-bit precision
	fp64 OS_GetTime64();
	// Sleep for the specified amount of seconds
	void OS_Sleep(fp32 Seconds);
	// Print a message to standard output and trace loggers
	void OS_TraceMessage(const char *pFmt, ...);
	// Copy a file
	bool OS_FileCopy(const CString &SourceFile, const CString &DestFile);
	// Checks if a file exists
	bool OS_FileExist(const CString &Filename);
	// Creates a new directory
	bool OS_CreateDirectory(const CString &Directory);
	// Set current working directory
	void OS_SetCurrentDirectory(const CString &Path);
	// Traverse all files in a directory and subdirectories
	bool OS_TraverseDirectory(const class CFilePath &, bool bRecursive, class CTraverseCallback *);

	// ----------------------------------------------------------------
	// Threads
	typedef void (*ThreadFunc)(void *);

	// Create a new thread
	ThreadT	Thread_Create(ThreadFunc pfnFunc, void *pData = 0x0);
	// Destroy the specified thread
	void Thread_Destroy(ThreadT hThread);
	// Wait for the specified thread to finish
	void Thread_Wait(ThreadT hThread);
	// Returns true if the specified thread is running
	bool Thread_IsActive(ThreadT hThread);
	// Returns the id of the active thread
	ThreadT	Thread_GetId();

	// ----------------------------------------------------------------
	// Mutex
	MutexT	Mutex_Create();
	void	Mutex_Destroy(MutexT hMutex);
	void	Mutex_Lock(MutexT hMutex);
	void	Mutex_Unlock(MutexT hMutex);

	// ----------------------------------------------------------------
	// Atomics
	typedef int AtomicT;

	void	Atomic_Increment(AtomicT &);
	void	Atomic_Decrement(AtomicT &);

	// ----------------------------------------------------------------
	// CPU
	int						CPU_GetNumProcessors();
	template<class T> void	CPU_ByteSwapLEtoCPU(T &v);
	template<class T> void	CPU_ByteSwapBEtoCPU(T &v);
	template<class T> void	CPU_ByteSwapCPUtoLE(T &v);
	template<class T> void	CPU_ByteSwapCPUtoBE(T &v);

	//////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Class:		CTraverseCallback
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	class CTraverseCallback
	{
	public:
		virtual void OnFile(const CFilePath &ParentDirectory, const char *pName) { }
		virtual void OnDirectory(const CFilePath &ParentDirectory, const char *pName) { }
		virtual void OnLeaveDirectory() { }
	};

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Class:		CSignalContext
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	class CSignalContext
	{
	public:
		static CSignal0 ms_AbortSignal;
	};

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Class:		CMutex
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	class CMutex
	{
	public:
		CMutex();
		CMutex(int hMutex);
		CMutex(const CMutex &);
		~CMutex();

		void	Lock();
		void	Unlock();
		int		GetMutexId() const { return m_hMutex; }

	private:
		void operator = (const CMutex &) {}

	private:
		MutexT m_hMutex;
		bool m_bOwner : 1;
	};

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Class:		CScopeMutexLock
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	class CScopeMutexLock
	{
	public:
		CScopeMutexLock(CMutex Mutex) : m_Mutex(Mutex)	{ m_Mutex.Lock(); }
		~CScopeMutexLock()								{ m_Mutex.Unlock(); }

	private:
		CMutex m_Mutex;
	};

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Class:		TByteSwapper
	// Description: N/A
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	template <typename T, int TSIZE>
	class TByteSwapper
	{
	public:
		static void Swap(T &v)
		{
			T Copy = v;

			int8 *pSrc = (int8*)&Copy + TSIZE - 1;
			int8 *pDst = (int8*)&v;

			for (int i = 0; i < TSIZE; i++)
				*pDst++ = *pSrc--;
		}
	};

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Class:		TByteSwapper
	// Description: 8-bit
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	template <typename T>
	class TByteSwapper<T, 1>
	{
	public:
		static void Swap(T &v) { }
	};

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Class:		TByteSwapper
	// Description: 16-bit integer
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	template <typename T>
	class TByteSwapper<T, 2>
	{
	public:
		static void Swap(T &v) { v = (v>>8)|((v&0xFF)<<8); }
	};

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Class:		TByteSwapper
	// Description: 32-bit integer
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	template <>
	class TByteSwapper<int32, 4>
	{
	public:
		static void Swap(int32 &v) { v = ((v>>24)|((v&0xFF0000)>>8)|((v&0xFF00)<<8)|((v&0xFF)<<24)); }
	};

	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	// Class:		TByteSwapper
	// Description: 32-bit integer
	// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
	template <>
	class TByteSwapper<uint32, 4>
	{
	public:
		static void Swap(uint32 &v) { v = ((v>>24)|((v&0xFF0000)>>8)|((v&0xFF00)<<8)|((v&0xFF)<<24)); }
	};

#if defined D_CPU_ENDIAN_LITTLE
	template<class T> void CPU_ByteSwapLEtoCPU(T &v) { }
	template<class T> void CPU_ByteSwapBEtoCPU(T &v) { TByteSwapper<T, sizeof(T)>::Swap(v); }
	template<class T> void CPU_ByteSwapCPUtoLE(T &v) { }
	template<class T> void CPU_ByteSwapCPUtoBE(T &v) { TByteSwapper<T, sizeof(T)>::Swap(v); }
#elif defined D_CPU_ENDIAN_BIG
	template<class T> void CPU_ByteSwapLEtoCPU(T &v) { TByteSwapper<T, sizeof(T)>::Swap(v); }
	template<class T> void CPU_ByteSwapBEtoCPU(T &v) { }
	template<class T> void CPU_ByteSwapCPUtoLE(T &v) { TByteSwapper<T, sizeof(T)>::Swap(v); }
	template<class T> void CPU_ByteSwapCPUtoBE(T &v) { }
#else
	#error "CPU endian not defined"
#endif
}

// ----------------------------------------------------------------
// Macros
#define F_SCOPEMUTEXLOCK(x) CScopeMutexLock ScopeMutexLock(x)

#endif
