// ----------------------------------------------------------------
// File: unittest_streamer.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <atomic>
#include <framework/base/system/filesystem.h>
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

static constexpr size_t TestPoolSize = 1024 * 1024; // 1 MB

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

// Helper: callback receiver that copies data inside the callback
struct LCallbackReceiver
{
	FStreamStatus        m_Status   = FStreamStatus::PENDING;
	FArray<uint8>        m_Data;
	std::atomic<int>     m_nCallbacks;

	LCallbackReceiver() : m_nCallbacks(0) {}

	void OnComplete(const FStreamResult& Result)
	{
		m_Status = Result.m_Status;
		if (Result.m_pData && Result.m_nBytes > 0)
		{
			m_Data.SetNum(int(Result.m_nBytes));
			FMemory::Copy(m_Data.GetPtr(), Result.m_pData, size_t(Result.m_nBytes));
		}
		m_nCallbacks.fetch_add(1);
	}

	FStreamCallback MakeCallback()
	{
		return FStreamCallback::MemberConstruct<LCallbackReceiver, &LCallbackReceiver::OnComplete>(this);
	}
};

// ----------------------------------------------------------------
// Function:	FUnitTest_FStreamer_BasicRead
// Description: Read a known file and verify the received data
// ----------------------------------------------------------------
static int FUnitTest_FStreamer_BasicRead()
{
	const char pContent[] = "Hello, FStreamer!";
	const fint ContentLen = fint(sizeof(pContent) - 1);

	const FString Filename = CreateTempFile(pContent, ContentLen);

	FThreadPool Pool("StreamerTestPool", 2);
	FStreamingBuffer StreamPool;
	if (!StreamPool.Create(TestPoolSize))
		return __LINE__;

	FStreamer Streamer;
	if (!Streamer.Create(Pool, StreamPool))
		return __LINE__;

	LCallbackReceiver Receiver;
	const FStreamHandle Handle = Streamer.Request(Filename, FStreamPriority::NORMAL, Receiver.MakeCallback());

	if (Handle.IsInvalid())
		return __LINE__;

	Streamer.Wait(Handle);
	Streamer.DispatchCallbacks();

	if (Receiver.m_nCallbacks.load() != 1)
		return __LINE__;
	if (Receiver.m_Status != FStreamStatus::COMPLETED)
		return __LINE__;
	if (Receiver.m_Data.GetNum() != int(ContentLen))
		return __LINE__;
	if (memcmp(Receiver.m_Data.GetPtr(), pContent, size_t(ContentLen)) != 0)
		return __LINE__;

	FFileSystem::FileDelete(Filename);
	return 0;
}

// ----------------------------------------------------------------
// Function:	FUnitTest_FStreamer_InvalidPath
// Description: Requesting a nonexistent file should return an invalid handle
// ----------------------------------------------------------------
static int FUnitTest_FStreamer_InvalidPath()
{
	FThreadPool Pool("StreamerTestPool", 2);
	FStreamingBuffer StreamPool;
	StreamPool.Create(TestPoolSize);

	FStreamer Streamer;
	Streamer.Create(Pool, StreamPool);

	LCallbackReceiver Receiver;
	const FStreamHandle Handle = Streamer.Request(
		"__nonexistent_file_12345__.bin",
		FStreamPriority::NORMAL,
		Receiver.MakeCallback());

	if (!Handle.IsInvalid())
		return __LINE__;
	if (Receiver.m_nCallbacks.load() != 0)
		return __LINE__;

	return 0;
}

// ----------------------------------------------------------------
// Function:	FUnitTest_FStreamer_CancelPending
// Description: Cancel a request before it starts executing.
//              The callback must fire with Cancelled status
// ----------------------------------------------------------------
static int FUnitTest_FStreamer_CancelPending()
{
	const char pContent[] = "CancelTest";
	const FString Filename = CreateTempFile(pContent, fint(sizeof(pContent) - 1));

	// Single-thread pool: block the worker so the request queues up
	FThreadPool Pool("StreamerTestPool", 1);
	FStreamingBuffer StreamPool;
	StreamPool.Create(TestPoolSize);

	FStreamer Streamer;
	Streamer.Create(Pool, StreamPool);

	Pool.Schedule([]() { FSystem::ThreadSleep(0.05); });

	LCallbackReceiver Receiver;
	const FStreamHandle Handle = Streamer.Request(Filename, FStreamPriority::NORMAL, Receiver.MakeCallback());

	const bool bCancelled = Streamer.Cancel(Handle);

	Streamer.Wait(Handle);
	Streamer.DispatchCallbacks();

	if (bCancelled)
	{
		if (Receiver.m_Status != FStreamStatus::CANCELLED)
			return __LINE__;
	}

	if (Receiver.m_nCallbacks.load() != 1)
		return __LINE__;

	FFileSystem::FileDelete(Filename);
	return 0;
}

// ----------------------------------------------------------------
// Function:	FUnitTest_FStreamer_MultipleRequests
// Description: Submit many concurrent requests and verify all complete
// ----------------------------------------------------------------
static int FUnitTest_FStreamer_MultipleRequests()
{
	static constexpr int NumFiles = 10;

	FString aFilenames[NumFiles];
	for (int i = 0; i < NumFiles; i++)
	{
		const char* const pContent = "MultipleRequestsContent";
		aFilenames[i] = CreateTempFile(pContent, fint(strlen(pContent)));
	}

	FThreadPool Pool("StreamerTestPool", 4);
	FStreamingBuffer StreamPool;
	StreamPool.Create(TestPoolSize);

	FStreamer Streamer;
	Streamer.Create(Pool, StreamPool);

	FStreamHandle aHandles[NumFiles];
	LCallbackReceiver aReceivers[NumFiles];
	for (int i = 0; i < NumFiles; i++)
		aHandles[i] = Streamer.Request(aFilenames[i], FStreamPriority::NORMAL, aReceivers[i].MakeCallback());

	for (int i = 0; i < NumFiles; i++)
		Streamer.Wait(aHandles[i]);
	Streamer.DispatchCallbacks();

	for (int i = 0; i < NumFiles; i++)
	{
		if (aReceivers[i].m_Status != FStreamStatus::COMPLETED)
			return __LINE__;
		if (aReceivers[i].m_nCallbacks.load() != 1)
			return __LINE__;
	}

	for (int i = 0; i < NumFiles; i++)
		FFileSystem::FileDelete(aFilenames[i]);

	return 0;
}

// ----------------------------------------------------------------
// Function:	FUnitTest_FStreamer_PartialRead
// Description: Verify that a partial read returns only the requested bytes at the correct offset
// ----------------------------------------------------------------
static int FUnitTest_FStreamer_PartialRead()
{
	const char pContent[] = "ABCDEFGHIJ";
	const FString Filename = CreateTempFile(pContent, fint(sizeof(pContent) - 1));

	FThreadPool Pool("StreamerTestPool", 2);
	FStreamingBuffer StreamPool;
	StreamPool.Create(TestPoolSize);

	FStreamer Streamer;
	Streamer.Create(Pool, StreamPool);

	// Read 3 bytes starting at offset 2 — expected "CDE"
	LCallbackReceiver Receiver;
	const FStreamHandle Handle = Streamer.Request(
		new FFileReader(Filename),
		2,   // Offset
		3,   // nBytes
		FStreamPriority::NORMAL,
		Receiver.MakeCallback());

	Streamer.Wait(Handle);
	Streamer.DispatchCallbacks();

	if (Receiver.m_Status != FStreamStatus::COMPLETED)
		return __LINE__;
	if (Receiver.m_Data.GetNum() != 3)
		return __LINE__;
	if (memcmp(Receiver.m_Data.GetPtr(), "CDE", 3) != 0)
		return __LINE__;

	FFileSystem::FileDelete(Filename);
	return 0;
}

// ----------------------------------------------------------------
// Function:	FUnitTest_FStreamer_PoolWaiting
// Description: Submit a request that fills the pool, then a second request;
//              verify the second waits and completes after the first is dispatched
// ----------------------------------------------------------------
static int FUnitTest_FStreamer_PoolWaiting()
{
	// Two files — each just over half the pool so only one fits at a time
	const size_t HalfPool = TestPoolSize / 2 + 1;
	FArray<uint8> BigData;
	BigData.SetNum(int(HalfPool));
	FMemory::Fill(BigData.GetPtr(), HalfPool, 0xAB);

	const FString FilenameA = CreateTempFile(BigData.GetPtr(), fint(HalfPool));
	const FString FilenameB = CreateTempFile(BigData.GetPtr(), fint(HalfPool));

	FThreadPool Pool("StreamerTestPool", 1);
	FStreamingBuffer StreamPool;
	StreamPool.Create(TestPoolSize);

	FStreamer Streamer;
	Streamer.Create(Pool, StreamPool);

	LCallbackReceiver ReceiverA;
	LCallbackReceiver ReceiverB;

	const FStreamHandle hA = Streamer.Request(FilenameA, FStreamPriority::NORMAL, ReceiverA.MakeCallback());
	const FStreamHandle hB = Streamer.Request(FilenameB, FStreamPriority::NORMAL, ReceiverB.MakeCallback());

	if (hA.IsInvalid() || hB.IsInvalid())
		return __LINE__;

	// hB should be PENDING waiting for pool memory
	Streamer.Wait(hA);
	Streamer.DispatchCallbacks(); // frees A's pool memory, schedules B

	if (ReceiverA.m_Status != FStreamStatus::COMPLETED)
		return __LINE__;
	if (ReceiverA.m_nCallbacks.load() != 1)
		return __LINE__;

	// B should now be scheduled — wait and dispatch
	Streamer.Wait(hB);
	Streamer.DispatchCallbacks();

	if (ReceiverB.m_Status != FStreamStatus::COMPLETED)
		return __LINE__;
	if (ReceiverB.m_nCallbacks.load() != 1)
		return __LINE__;

	FFileSystem::FileDelete(FilenameA);
	FFileSystem::FileDelete(FilenameB);
	return 0;
}

// ----------------------------------------------------------------
// Function:	FUnitTest_FStreamer_PoolTooLarge
// Description: Submitting a file larger than the entire pool must log an error
//              and return an invalid handle
// ----------------------------------------------------------------
static int FUnitTest_FStreamer_PoolTooLarge()
{
	// Create a file that is larger than the pool
	const size_t FileSize = TestPoolSize + 1;
	FArray<uint8> Data;
	Data.SetNum(int(FileSize));
	FMemory::Fill(Data.GetPtr(), FileSize, 0xCD);

	const FString Filename = CreateTempFile(Data.GetPtr(), fint(FileSize));

	FThreadPool Pool("StreamerTestPool", 1);
	FStreamingBuffer StreamPool;
	StreamPool.Create(TestPoolSize);

	FStreamer Streamer;
	Streamer.Create(Pool, StreamPool);

	// Suppress and capture the expected FLog::Error so it doesn't pollute test output
	FThreadLogger Logger(FThreadLogger::SUPRESS_ERROR);
	FScopeLogger ScopeLogger(&Logger);

	LCallbackReceiver Receiver;
	const FStreamHandle Handle = Streamer.Request(Filename, FStreamPriority::NORMAL, Receiver.MakeCallback());

	if (!Handle.IsInvalid())
		return __LINE__;
	if (Receiver.m_nCallbacks.load() != 0)
		return __LINE__;
	if (Logger.GetNumErrors() != 1)
		return __LINE__;

	FFileSystem::FileDelete(Filename);
	return 0;
}

F_UNITTEST_REGISTER("FStreamer_BasicRead",       FUnitTest_FStreamer_BasicRead);
F_UNITTEST_REGISTER("FStreamer_InvalidPath",     FUnitTest_FStreamer_InvalidPath);
F_UNITTEST_REGISTER("FStreamer_CancelPending",   FUnitTest_FStreamer_CancelPending);
F_UNITTEST_REGISTER("FStreamer_MultipleRequests",FUnitTest_FStreamer_MultipleRequests);
F_UNITTEST_REGISTER("FStreamer_PartialRead",     FUnitTest_FStreamer_PartialRead);
F_UNITTEST_REGISTER("FStreamer_PoolWaiting",     FUnitTest_FStreamer_PoolWaiting);
F_UNITTEST_REGISTER("FStreamer_PoolTooLarge",    FUnitTest_FStreamer_PoolTooLarge);
