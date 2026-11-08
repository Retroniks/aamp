// ----------------------------------------------------------------
// File: unittest_streamer.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <atomic>
#include <cstring>
#include <framework/base/platform/filesystem.h>
#include <framework/base/system/system.h>
#include <framework/base/types/guid.h>
#include <framework/base/concurrency/threadpool.h>
#include <framework/base/concurrency/mutex.h>
#include <framework/base/io/filestream.h>
#include <framework/base/log/log.h>
#include <framework/base/log/threadlogger.h>
#include <framework/base/io/streamer.h>
#include <framework/base/io/streamingbuffer.h>
#include "unittest.h"

static constexpr size_t TEST_POOL_SIZE = 1024 * 1024; // 1 MB

// Helper: write a temp file and return its name
static FString CreateTempFile(const void* pData, fint nBytes)
{
	FGuid64 Guid;
	Guid.Generate();
	const FString Filename = Guid.GetStringValue();

	FFileWriter Writer(Filename);
	Writer.Write(pData, nBytes);
	Writer.Flush();

	return Filename;
}

// RAII wrapper: creates a temp file on construction, deletes it on destruction
struct FStreamerTempFile
{
	FString m_Path;

	FStreamerTempFile() = default;
	FStreamerTempFile(const void* pData, fint nBytes) { m_Path = CreateTempFile(pData, nBytes); }
	~FStreamerTempFile() { if (!m_Path.IsEmpty()) FFileSystem::DeleteFile(m_Path); }

	const FString& GetPath() const { return m_Path; }
	bool IsValid() const { return !m_Path.IsEmpty(); }

	F_DELETE_COPY_MOVE_ASSIGN(FStreamerTempFile);
};

// Helper: callback receiver that copies data inside the callback and stores the result for Release()
struct FCallbackReceiver
{
	FStreamStatus m_Status = FStreamStatus::PENDING;
	FArray<uint8> m_Data;
	std::atomic<int> m_nCallbacks;

	FCallbackReceiver() : m_nCallbacks(0) {}

	void OnReceive(FStreamResult& r)
	{
		m_Status = r.m_Status;
		const fint Size = r.m_Reader.GetSize();
		if (Size > 0)
		{
			m_Data.SetNum(int(Size));
			r.m_Reader.Read(m_Data.GetPtr(), Size);
		}
		m_nCallbacks.fetch_add(1);
	}

	FStreamCallback MakeCallback()
	{
		return FDelegateFactory::Create<&FCallbackReceiver::OnReceive>(this);
	}
};

// Reader that waits until the test allows its first read to continue
struct FBlockingMemoryReader : public FMemoryReader
{
	FBlockingMemoryReader(const void* pData, fint Size) : FMemoryReader(pData, Size) { }

	virtual fint Read(void* pDest, fint nBytes) override
	{
		m_Mutex.Lock();
		m_bStarted = true;
		m_Started.Broadcast();
		while (m_bContinue == false)
			m_Continue.Wait(m_Mutex);
		m_Mutex.Unlock();

		return FMemoryReader::Read(pDest, nBytes);
	}

	void WaitUntilStarted()
	{
		m_Mutex.Lock();
		while (m_bStarted == false)
			m_Started.Wait(m_Mutex);
		m_Mutex.Unlock();
	}

	void Continue()
	{
		m_Mutex.Lock();
		m_bContinue = true;
		m_Continue.Broadcast();
		m_Mutex.Unlock();
	}

	FMutex m_Mutex;
	FCondition m_Started;
	FCondition m_Continue;
	bool m_bStarted = false;
	bool m_bContinue = false;
};

// Releases a blocked reader when the test exits early
struct FContinueOnExit
{
	~FContinueOnExit() { m_rReader.Continue(); }

	FBlockingMemoryReader& m_rReader;
};

// ----------------------------------------------------------------
// Function:	FUnitTest_FStreamer_BasicRead
// Description:	Read a known file and verify the received data
// ----------------------------------------------------------------
static int FUnitTest_FStreamer_BasicRead()
{
	const char pContent[] = "Hello, FStreamer!";
	const fint ContentLen = fint(sizeof(pContent) - 1);

	FStreamerTempFile TempFile(pContent, ContentLen);

	FThreadPool Pool("StreamerTestPool", 2);
	FStreamingBuffer StreamPool;
	if (!StreamPool.Create(TEST_POOL_SIZE))
		return __LINE__;

	FStreamer Streamer;
	if (!Streamer.Create(Pool, StreamPool))
		return __LINE__;

	FFileReader File(TempFile.GetPath());
	if (!File.IsReady())
		return __LINE__;

	FCallbackReceiver Receiver;
	const FStreamHandle Handle = Streamer.Request(File, File.GetSize(), FStreamPriority::NORMAL, Receiver.MakeCallback(), FStreamDispatch::MAIN_THREAD);

	if (Handle.IsInvalid())
		return __LINE__;

	Streamer.Wait(Handle);
	Streamer.DispatchCallbacks();
	Streamer.Release(Handle);

	if (Receiver.m_nCallbacks.load() != 1)
		return __LINE__;
	if (Receiver.m_Status != FStreamStatus::COMPLETED)
		return __LINE__;
	if (Receiver.m_Data.GetNum() != int(ContentLen))
		return __LINE__;
	if (std::memcmp(Receiver.m_Data.GetPtr(), pContent, size_t(ContentLen)) != 0)
		return __LINE__;

	return 0;
}

// ----------------------------------------------------------------
// Function:	FUnitTest_FStreamer_OwnedReader
// Description:	Read an owned reader after the submitting scope exits
// ----------------------------------------------------------------
static int FUnitTest_FStreamer_OwnedReader()
{
	const char pContent[] = "Owned reader";
	const fint ContentLen = fint(sizeof(pContent) - 1);
	FStreamerTempFile TempFile(pContent, ContentLen);

	FThreadPool Pool("StreamerTestPool", 2);
	FStreamingBuffer StreamPool;
	if (!StreamPool.Create(TEST_POOL_SIZE))
		return __LINE__;

	FStreamer Streamer;
	if (!Streamer.Create(Pool, StreamPool))
		return __LINE__;

	FUniquePtr<FReader> Reader(new FFileReader(TempFile.GetPath()));
	if (!Reader->IsReady())
		return __LINE__;

	FCallbackReceiver Receiver;
	const FStreamHandle Handle = Streamer.Request(FMove(Reader), ContentLen, FStreamPriority::NORMAL, Receiver.MakeCallback(), FStreamDispatch::MAIN_THREAD);
	if (Handle.IsInvalid() || Reader.IsValid())
		return __LINE__;

	Streamer.Wait(Handle);
	Streamer.DispatchCallbacks();
	Streamer.Release(Handle);

	if (Receiver.m_Status != FStreamStatus::COMPLETED || Receiver.m_Data.GetNum() != int(ContentLen))
		return __LINE__;
	if (std::memcmp(Receiver.m_Data.GetPtr(), pContent, size_t(ContentLen)) != 0)
		return __LINE__;

	return 0;
}

// ----------------------------------------------------------------
// Function:	FUnitTest_FStreamer_InvalidPath
// Description:	Requesting a nonexistent file returns an invalid handle without firing callback
// ----------------------------------------------------------------
static int FUnitTest_FStreamer_InvalidPath()
{
	FThreadPool Pool("StreamerTestPool", 2);
	FStreamingBuffer StreamPool;
	StreamPool.Create(TEST_POOL_SIZE);

	FStreamer Streamer;
	Streamer.Create(Pool, StreamPool);

	FCallbackReceiver Receiver;
	const FStreamHandle Handle = Streamer.Request(
		"__nonexistent_file_12345__.bin",
		FStreamPriority::NORMAL,
		Receiver.MakeCallback(),
		FStreamDispatch::MAIN_THREAD);

	if (!Handle.IsInvalid())
		return __LINE__;
	if (Receiver.m_nCallbacks.load() != 0)
		return __LINE__;

	return 0;
}

// ----------------------------------------------------------------
// Function:	FUnitTest_FStreamer_CancelPending
// Description:	Cancel a request while it is waiting for pool memory
//				No callback must fire and the handle is immediately invalid
// ----------------------------------------------------------------
static int FUnitTest_FStreamer_CancelPending()
{
	// Two files each just over half the pool - only one fits at a time
	const size_t HalfPool = TEST_POOL_SIZE / 2 + 1;
	FArray<uint8> BigData;
	BigData.SetNum(int(HalfPool));
	FMemory::Fill(BigData.GetPtr(), HalfPool, 0xAB);
	FStreamerTempFile TempFileA(BigData.GetPtr(), fint(HalfPool));
	FStreamerTempFile TempFileB(BigData.GetPtr(), fint(HalfPool));

	FThreadPool Pool("StreamerTestPool", 1);
	FStreamingBuffer StreamPool;
	StreamPool.Create(TEST_POOL_SIZE);

	FStreamer Streamer;
	Streamer.Create(Pool, StreamPool);

	FCallbackReceiver ReceiverA;
	FCallbackReceiver ReceiverB;

	FFileReader FileA(TempFileA.GetPath());
	FFileReader FileB(TempFileB.GetPath());
	if (!FileA.IsReady() || !FileB.IsReady())
		return __LINE__;

	const FStreamHandle hA = Streamer.Request(FileA, FileA.GetSize(), FStreamPriority::NORMAL, ReceiverA.MakeCallback(), FStreamDispatch::MAIN_THREAD);
	const FStreamHandle hB = Streamer.Request(FileB, FileB.GetSize(), FStreamPriority::NORMAL, ReceiverB.MakeCallback(), FStreamDispatch::MAIN_THREAD);

	// B must be waiting for pool memory - cancel it immediately, no callback
	const bool bCancelled = Streamer.Cancel(hB);
	if (!bCancelled)
		return __LINE__;
	if (ReceiverB.m_nCallbacks.load() != 0)
		return __LINE__;

	// Complete A normally
	Streamer.Wait(hA);
	Streamer.DispatchCallbacks();
	Streamer.Release(hA);

	if (ReceiverA.m_Status != FStreamStatus::COMPLETED)
		return __LINE__;
	if (ReceiverA.m_nCallbacks.load() != 1)
		return __LINE__;

	return 0;
}

// ----------------------------------------------------------------
// Function:	FUnitTest_FStreamer_ReleasePending
// Description:	Release a request while it is waiting for pool memory
// ----------------------------------------------------------------
static int FUnitTest_FStreamer_ReleasePending()
{
	const size_t HalfPool = TEST_POOL_SIZE / 2 + 1;
	FArray<uint8> BigData;
	BigData.SetNum(int(HalfPool));
	FMemory::Fill(BigData.GetPtr(), HalfPool, 0xAB);

	FThreadPool Pool("StreamerTestPool", 1);
	FStreamingBuffer StreamPool;
	StreamPool.Create(TEST_POOL_SIZE);

	FCallbackReceiver ReceiverA;
	FCallbackReceiver ReceiverB;

	FBlockingMemoryReader ReaderA(BigData.GetPtr(), fint(HalfPool));
	FMemoryReader ReaderB(BigData.GetPtr(), fint(HalfPool));

	// The streamer must join its worker before either reader or callback receiver is destroyed
	FStreamer Streamer;
	Streamer.Create(Pool, StreamPool);

	const FStreamHandle hA = Streamer.Request(ReaderA, ReaderA.GetSize(), FStreamPriority::NORMAL, ReceiverA.MakeCallback(), FStreamDispatch::MAIN_THREAD);
	if (hA.IsInvalid())
		return __LINE__;

	FContinueOnExit ContinueOnExit{ ReaderA };
	ReaderA.WaitUntilStarted();
	const FStreamHandle hB = Streamer.Request(ReaderB, ReaderB.GetSize(), FStreamPriority::NORMAL, ReceiverB.MakeCallback(), FStreamDispatch::MAIN_THREAD);
	if (hB.IsInvalid())
		return __LINE__;

	const FStreamerQueueInfo InitialQueueInfo = Streamer.GetQueueInfo();
	if (InitialQueueInfo.m_RequestCount != 2 || InitialQueueInfo.m_Bytes != int64(HalfPool * 2))
		return __LINE__;

	Streamer.Release(hB);
	const FStreamerQueueInfo WaitingReleasedQueueInfo = Streamer.GetQueueInfo();
	if (WaitingReleasedQueueInfo.m_RequestCount != 1 || WaitingReleasedQueueInfo.m_Bytes != int64(HalfPool))
		return __LINE__;
	if (ReceiverB.m_nCallbacks.load() != 0)
		return __LINE__;

	ReaderA.Continue();
	Streamer.Wait(hA);
	Streamer.DispatchCallbacks();
	Streamer.Release(hA);

	const FStreamerQueueInfo FinalQueueInfo = Streamer.GetQueueInfo();
	if (FinalQueueInfo.m_RequestCount != 0 || FinalQueueInfo.m_Bytes != 0)
		return __LINE__;

	return 0;
}

// ----------------------------------------------------------------
// Function:	FUnitTest_FStreamer_MultipleRequests
// Description:	Submit many concurrent requests and verify all complete
// ----------------------------------------------------------------
static int FUnitTest_FStreamer_MultipleRequests()
{
	static constexpr int NUM_FILES = 10;

	FStreamerTempFile aTempFiles[NUM_FILES];
	for (int i = 0; i < NUM_FILES; i++)
	{
		const char* const pContent = "MultipleRequestsContent";
		aTempFiles[i].m_Path = CreateTempFile(pContent, fint(std::strlen(pContent)));
	}

	FThreadPool Pool("StreamerTestPool", 4);
	FStreamingBuffer StreamPool;
	StreamPool.Create(TEST_POOL_SIZE);

	FStreamer Streamer;
	Streamer.Create(Pool, StreamPool);

	FStreamHandle aHandles[NUM_FILES];
	FCallbackReceiver aReceivers[NUM_FILES];
	FFileReader aFiles[NUM_FILES];
	for (int i = 0; i < NUM_FILES; i++)
	{
		aFiles[i].Open(aTempFiles[i].GetPath());
		aHandles[i] = Streamer.Request(aFiles[i], aFiles[i].GetSize(), FStreamPriority::NORMAL, aReceivers[i].MakeCallback(), FStreamDispatch::MAIN_THREAD);
	}

	for (int i = 0; i < NUM_FILES; i++)
		Streamer.Wait(aHandles[i]);
	Streamer.DispatchCallbacks();
	for (int i = 0; i < NUM_FILES; i++)
		Streamer.Release(aHandles[i]);

	for (int i = 0; i < NUM_FILES; i++)
	{
		if (aReceivers[i].m_Status != FStreamStatus::COMPLETED)
			return __LINE__;
		if (aReceivers[i].m_nCallbacks.load() != 1)
			return __LINE__;
	}

	return 0;
}

// ----------------------------------------------------------------
// Function:	FUnitTest_FStreamer_PartialRead
// Description:	Verify that a partial read returns only the requested bytes at the correct offset
// ----------------------------------------------------------------
static int FUnitTest_FStreamer_PartialRead()
{
	const char pContent[] = "ABCDEFGHIJ";
	FStreamerTempFile TempFile(pContent, fint(sizeof(pContent) - 1));

	FThreadPool Pool("StreamerTestPool", 2);
	FStreamingBuffer StreamPool;
	StreamPool.Create(TEST_POOL_SIZE);

	FStreamer Streamer;
	Streamer.Create(Pool, StreamPool);

	// Read 3 bytes starting at offset 2 - expected "CDE"
	FFileReader File(TempFile.GetPath());
	if (!File.IsReady())
		return __LINE__;

	FCallbackReceiver Receiver;
	const FStreamHandle Handle = Streamer.Request(
		File,
		2, // Offset
		3, // nBytes
		FStreamPriority::NORMAL,
		Receiver.MakeCallback(),
		FStreamDispatch::MAIN_THREAD);

	Streamer.Wait(Handle);
	Streamer.DispatchCallbacks();
	Streamer.Release(Handle);

	if (Receiver.m_Status != FStreamStatus::COMPLETED)
		return __LINE__;
	if (Receiver.m_Data.GetNum() != 3)
		return __LINE__;
	if (std::memcmp(Receiver.m_Data.GetPtr(), "CDE", 3) != 0)
		return __LINE__;

	return 0;
}

// ----------------------------------------------------------------
// Function:	FUnitTest_FStreamer_PoolWaiting
// Description:	Submit a request that fills the pool, then a second request;
//				verify the second waits and completes after the first is dispatched
// ----------------------------------------------------------------
static int FUnitTest_FStreamer_PoolWaiting()
{
	// Two files - each just over half the pool so only one fits at a time
	const size_t HalfPool = TEST_POOL_SIZE / 2 + 1;
	FArray<uint8> BigData;
	BigData.SetNum(int(HalfPool));
	FMemory::Fill(BigData.GetPtr(), HalfPool, 0xAB);

	FStreamerTempFile TempFileA(BigData.GetPtr(), fint(HalfPool));
	FStreamerTempFile TempFileB(BigData.GetPtr(), fint(HalfPool));

	FThreadPool Pool("StreamerTestPool", 1);
	FStreamingBuffer StreamPool;
	StreamPool.Create(TEST_POOL_SIZE);

	FStreamer Streamer;
	Streamer.Create(Pool, StreamPool);

	FCallbackReceiver ReceiverA;
	FCallbackReceiver ReceiverB;

	FFileReader FileA(TempFileA.GetPath());
	FFileReader FileB(TempFileB.GetPath());
	if (!FileA.IsReady() || !FileB.IsReady())
		return __LINE__;

	const FStreamHandle hA = Streamer.Request(FileA, FileA.GetSize(), FStreamPriority::NORMAL, ReceiverA.MakeCallback(), FStreamDispatch::MAIN_THREAD);
	const FStreamHandle hB = Streamer.Request(FileB, FileB.GetSize(), FStreamPriority::NORMAL, ReceiverB.MakeCallback(), FStreamDispatch::MAIN_THREAD);

	if (hA.IsInvalid() || hB.IsInvalid())
		return __LINE__;

	// hB should be PENDING waiting for pool memory
	Streamer.Wait(hA);
	Streamer.DispatchCallbacks(); // fires A's callback; B still waiting (A's memory not freed yet)
	Streamer.Release(hA); // frees A's pool memory -> schedules B

	if (ReceiverA.m_Status != FStreamStatus::COMPLETED)
		return __LINE__;
	if (ReceiverA.m_nCallbacks.load() != 1)
		return __LINE__;

	// B should now be scheduled - wait and dispatch
	Streamer.Wait(hB);
	Streamer.DispatchCallbacks();
	Streamer.Release(hB);

	if (ReceiverB.m_Status != FStreamStatus::COMPLETED)
		return __LINE__;
	if (ReceiverB.m_nCallbacks.load() != 1)
		return __LINE__;

	return 0;
}

// ----------------------------------------------------------------
// Function:	FUnitTest_FStreamer_PoolTooLarge
// Description:	Submitting a file larger than the entire pool must log an error
//				and return an invalid handle
// ----------------------------------------------------------------
static int FUnitTest_FStreamer_PoolTooLarge()
{
	// Create a file that is larger than the pool
	const size_t FileSize = TEST_POOL_SIZE + 1;
	FArray<uint8> Data;
	Data.SetNum(int(FileSize));
	FMemory::Fill(Data.GetPtr(), FileSize, 0xCD);

	FStreamerTempFile TempFile(Data.GetPtr(), fint(FileSize));

	FThreadPool Pool("StreamerTestPool", 1);
	FStreamingBuffer StreamPool;
	StreamPool.Create(TEST_POOL_SIZE);

	FStreamer Streamer;
	Streamer.Create(Pool, StreamPool);

	// Suppress and capture the expected FLog::Error so it doesn't pollute test output
	FThreadLogger Logger(FThreadLogger::SUPPRESS_ERROR);
	FScopeLogger ScopeLogger(&Logger);

	FFileReader File(TempFile.GetPath());
	if (!File.IsReady())
		return __LINE__;

	FCallbackReceiver Receiver;
	const FStreamHandle Handle = Streamer.Request(File, File.GetSize(), FStreamPriority::NORMAL, Receiver.MakeCallback(), FStreamDispatch::MAIN_THREAD);

	if (!Handle.IsInvalid())
		return __LINE__;
	if (Receiver.m_nCallbacks.load() != 0)
		return __LINE__;
	if (Logger.GetNumErrors() != 1)
		return __LINE__;

	return 0;
}

// ----------------------------------------------------------------
// Struct:		FWorkerReceiver
// Description:	Callback receiver for WORKER_THREAD dispatch test - stores result
//				from a worker thread without capturing local variables
// ----------------------------------------------------------------
struct FWorkerReceiver
{
	std::atomic<int> m_nCallbacks;
	FStreamStatus m_Status = FStreamStatus::PENDING;
	FArray<uint8> m_Data;
	FMutex m_Mutex;
	FStreamer* m_pStreamer = nullptr;

	FWorkerReceiver() : m_nCallbacks(0) {}

	void OnReceive(FStreamResult& r)
	{
		F_CRITICAL_SECTION_SCOPE(m_Mutex);
		m_Status = r.m_Status;
		const fint Size = r.m_Reader.GetSize();
		if (Size > 0)
		{
			m_Data.SetNum(int(Size));
			r.m_Reader.Read(m_Data.GetPtr(), Size);
		}
		m_pStreamer->Release(r.m_Handle);
		m_nCallbacks.fetch_add(1);
	}
};

// ----------------------------------------------------------------
// Function:	FUnitTest_FStreamer_WorkerDispatch
// Description:	Verify that WORKER_THREAD dispatch fires the callback on
//				a worker thread without calling DispatchCallbacks()
// ----------------------------------------------------------------
static int FUnitTest_FStreamer_WorkerDispatch()
{
	const char pContent[] = "WorkerDispatchData";
	const fint ContentLen = fint(sizeof(pContent) - 1);
	FStreamerTempFile TempFile(pContent, ContentLen);

	FThreadPool Pool("StreamerTestPool", 2);
	FStreamingBuffer StreamPool;
	StreamPool.Create(TEST_POOL_SIZE);

	FStreamer Streamer;
	Streamer.Create(Pool, StreamPool);

	FWorkerReceiver Receiver;
	Receiver.m_pStreamer = &Streamer;

	FFileReader File(TempFile.GetPath());
	if (!File.IsReady())
		return __LINE__;

	const FStreamHandle Handle = Streamer.Request(
		File,
		File.GetSize(),
		FStreamPriority::NORMAL,
		FDelegateFactory::Create<&FWorkerReceiver::OnReceive>(&Receiver),
		FStreamDispatch::WORKER_THREAD);

	if (Handle.IsInvalid())
		return __LINE__;

	// Callback fires on the worker - no DispatchCallbacks() needed
	Streamer.Wait(Handle);
	while (Receiver.m_nCallbacks.load() == 0)
		FPlatform::ThreadYield();

	if (Receiver.m_nCallbacks.load() != 1)
		return __LINE__;
	if (Receiver.m_Status != FStreamStatus::COMPLETED)
		return __LINE__;

	{
		F_CRITICAL_SECTION_SCOPE(Receiver.m_Mutex);
		if (Receiver.m_Data.GetNum() != int(ContentLen))
			return __LINE__;
		if (std::memcmp(Receiver.m_Data.GetPtr(), pContent, size_t(ContentLen)) != 0)
			return __LINE__;
	}

	return 0;
}

// ----------------------------------------------------------------
// Function:	FUnitTest_FStreamer_RequestCount
// Description:	Verify GetRequestCount and GetRequestCountForPriority
// ----------------------------------------------------------------
static int FUnitTest_FStreamer_RequestCount()
{
	// Fill the pool so requests queue up and are countable before completion
	const size_t HalfPool = TEST_POOL_SIZE / 2 + 1;
	FArray<uint8> BigData;
	BigData.SetNum(int(HalfPool));

	FStreamerTempFile TempFileA(BigData.GetPtr(), fint(HalfPool));
	FStreamerTempFile TempFileB(BigData.GetPtr(), fint(HalfPool));

	FThreadPool Pool("StreamerTestPool", 1);
	FStreamingBuffer StreamPool;
	StreamPool.Create(TEST_POOL_SIZE);

	FStreamer Streamer;
	Streamer.Create(Pool, StreamPool);

	if (Streamer.GetRequestCount() != 0)
		return __LINE__;

	FCallbackReceiver ReceiverA;
	FCallbackReceiver ReceiverB;

	FFileReader FileA(TempFileA.GetPath());
	FFileReader FileB(TempFileB.GetPath());
	if (!FileA.IsReady() || !FileB.IsReady())
		return __LINE__;

	const FStreamHandle hA = Streamer.Request(FileA, FileA.GetSize(), FStreamPriority::HIGH, ReceiverA.MakeCallback(), FStreamDispatch::MAIN_THREAD);
	const FStreamHandle hB = Streamer.Request(FileB, FileB.GetSize(), FStreamPriority::NORMAL, ReceiverB.MakeCallback(), FStreamDispatch::MAIN_THREAD);

	if (Streamer.GetRequestCount() != 2)
		return __LINE__;
	if (Streamer.GetRequestCountForPriority(FStreamPriority::HIGH) != 1)
		return __LINE__;
	if (Streamer.GetRequestCountForPriority(FStreamPriority::NORMAL) != 1)
		return __LINE__;
	if (Streamer.GetRequestCountForPriority(FStreamPriority::LOW) != 0)
		return __LINE__;

	// Complete A; count drops to 1 only after Release
	Streamer.Wait(hA);
	Streamer.DispatchCallbacks();
	if (Streamer.GetRequestCount() != 2)
		return __LINE__;
	Streamer.Release(hA);
	if (Streamer.GetRequestCount() != 1)
		return __LINE__;
	if (Streamer.GetRequestCountForPriority(FStreamPriority::HIGH) != 0)
		return __LINE__;

	// Complete B
	Streamer.Wait(hB);
	Streamer.DispatchCallbacks();
	Streamer.Release(hB);
	if (Streamer.GetRequestCount() != 0)
		return __LINE__;

	return 0;
}

F_UNITTEST_REGISTER("FStreamer", "BasicRead", FUnitTest_FStreamer_BasicRead);
F_UNITTEST_REGISTER("FStreamer", "OwnedReader", FUnitTest_FStreamer_OwnedReader);
F_UNITTEST_REGISTER("FStreamer", "InvalidPath", FUnitTest_FStreamer_InvalidPath);
F_UNITTEST_REGISTER("FStreamer", "CancelPending", FUnitTest_FStreamer_CancelPending);
F_UNITTEST_REGISTER("FStreamer", "ReleasePending", FUnitTest_FStreamer_ReleasePending);
F_UNITTEST_REGISTER("FStreamer", "MultipleRequests", FUnitTest_FStreamer_MultipleRequests);
F_UNITTEST_REGISTER("FStreamer", "PartialRead", FUnitTest_FStreamer_PartialRead);
F_UNITTEST_REGISTER("FStreamer", "PoolWaiting", FUnitTest_FStreamer_PoolWaiting);
F_UNITTEST_REGISTER("FStreamer", "PoolTooLarge", FUnitTest_FStreamer_PoolTooLarge);
F_UNITTEST_REGISTER("FStreamer", "RequestCount", FUnitTest_FStreamer_RequestCount);
F_UNITTEST_REGISTER("FStreamer", "WorkerDispatch", FUnitTest_FStreamer_WorkerDispatch);
