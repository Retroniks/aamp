// ----------------------------------------------------------------
// File: unittest_queue.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <framework/base/container/queue.h>
#include <framework/base/container/string.h>
#include "unittest.h"

// ----------------------------------------------------------------
// Class:		FQueueTester
// Description:	Move-only value that tracks live instances
// ----------------------------------------------------------------
class FQueueTester
{
public:
	FQueueTester() = delete;
	explicit FQueueTester(int Value) : m_Value(Value) { ms_nLive++; }
	FQueueTester(const FQueueTester&) = delete;
	FQueueTester(FQueueTester&& rOther) noexcept : m_Value(rOther.m_Value) { rOther.m_Value = -1; ms_nLive++; }
	~FQueueTester() { ms_nLive--; }

	int GetValue() const { return m_Value; }
	static int GetLiveCount() { return ms_nLive; }

private:
	FQueueTester& operator = (const FQueueTester&) = delete;
	FQueueTester& operator = (FQueueTester&&) = delete;

private:
	int m_Value;
	inline static int ms_nLive = 0;
};

// ----------------------------------------------------------------
// Function:	FUnitTest_FQueue
// Description:	N/A
// ----------------------------------------------------------------
static int FUnitTest_FQueue()
{
	// Basic FIFO behavior and partial consumption
	{
		FQueue<int> Queue;
		if (!Queue.IsEmpty() || Queue.IsNonEmpty() || Queue.GetNum() != 0)
			return __LINE__;

		for (int i = 0; i < 2500; i++)
			Queue.Push(i);

		if (Queue.IsEmpty() || !Queue.IsNonEmpty() || Queue.GetNum() != 2500 || Queue.GetFirst() != 0)
			return __LINE__;

		for (int i = 0; i < 1250; i++)
		{
			if (Queue.Pop() != i)
				return __LINE__;
		}

		for (int i = 2500; i < 5000; i++)
			Queue.Push(i);

		for (int i = 1250; i < 5000; i++)
		{
			if (Queue.Pop() != i)
				return __LINE__;
		}

		if (!Queue.IsEmpty() || Queue.GetNum() != 0)
			return __LINE__;
	}

	// Copy construction and assignment preserve order
	{
		FQueue<FString> Source;
		Source.Push("first");
		Source.Push("second");
		Source.Push("third");

		FQueue<FString> Copy(Source);
		FQueue<FString> Assigned;
		Assigned.Push("discard");
		Assigned = Source;

		if (Copy.Pop() != "first" || Copy.Pop() != "second" || Copy.Pop() != "third")
			return __LINE__;
		if (Assigned.Pop() != "first" || Assigned.Pop() != "second" || Assigned.Pop() != "third")
			return __LINE__;
		if (Source.GetNum() != 3 || Source.GetFirst() != "first")
			return __LINE__;
	}

	// Move construction and assignment leave the source empty
	{
		FQueue<FString> Source;
		Source.Push("first");
		Source.Push("second");

		FQueue<FString> Moved(FMove(Source));
		if (Source.IsNonEmpty() || Moved.GetNum() != 2)
			return __LINE__;

		FQueue<FString> Assigned;
		Assigned.Push("discard");
		Assigned = FMove(Moved);
		if (Moved.IsNonEmpty() || Assigned.Pop() != "first" || Assigned.Pop() != "second")
			return __LINE__;
	}

	// Move-only non-default-constructible values are destroyed promptly
	{
		if (FQueueTester::GetLiveCount() != 0)
			return __LINE__;

		FQueue<FQueueTester> Queue;
		for (int i = 0; i < 64; i++)
			Queue.Push(FQueueTester(i));

		if (FQueueTester::GetLiveCount() != 64)
			return __LINE__;

		for (int i = 0; i < 32; i++)
		{
			FQueueTester Value = Queue.Pop();
			if (Value.GetValue() != i)
				return __LINE__;
		}

		if (FQueueTester::GetLiveCount() != 32)
			return __LINE__;

		Queue.Clear();
		if (FQueueTester::GetLiveCount() != 0)
			return __LINE__;
	}

	return 0;
}
F_UNITTEST_REGISTER("FQueue", nullptr, FUnitTest_FQueue);
