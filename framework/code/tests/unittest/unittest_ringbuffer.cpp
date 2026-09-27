// ----------------------------------------------------------------
// File: unittest_ringbuffer.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <framework/base/container/ringbuffer.h>
#include <framework/base/container/circularbuffer.h>
#include <framework/base/container/string.h>
#include "unittest.h"

// ----------------------------------------------------------------
// Class:		FRingBufferTester
// Description:	Test class with move semantics
// ----------------------------------------------------------------
class FRingBufferTester
{
public:
	FRingBufferTester() : m_pValue(nullptr)
	{
	}
	FRingBufferTester(int Value) : m_pValue(new int(Value))
	{
	}
	FRingBufferTester(const FRingBufferTester& o) : m_pValue(nullptr)
	{
		operator = (o);
	}
	FRingBufferTester(FRingBufferTester&& o) noexcept : m_pValue(nullptr)
	{
		operator = (FMove(o));
	}
	~FRingBufferTester()
	{
		delete m_pValue;
	}
	void operator = (const FRingBufferTester& o)
	{
		int* pNewValue = nullptr;
		if (o.m_pValue != nullptr)
			pNewValue = new int(*o.m_pValue);
		delete m_pValue;
		m_pValue = pNewValue;
	}
	void operator = (FRingBufferTester&& o) noexcept
	{
		delete m_pValue;
		m_pValue = o.m_pValue;
		o.m_pValue = nullptr;
	}
	int GetValue() const { return m_pValue ? *m_pValue : -1; }
	bool IsValid() const { return m_pValue != nullptr; }

private:
	int* m_pValue;
};

// ----------------------------------------------------------------
// Function:	FUnitTest_FRingBuffer
// Description:	Test FRingBuffer base functionality
// ----------------------------------------------------------------
static int FUnitTest_FRingBuffer()
{
	// Test basic push/pop with manual memory
	{
		int aBuffer[8];
		FRingBuffer<int> Ring;
		Ring.SetMemory(aBuffer, 8);

		if (!Ring.IsEmpty())
			return __LINE__;
		if (Ring.IsFull())
			return __LINE__;
		if (Ring.GetCapacity() != 8)
			return __LINE__;
		if (Ring.GetNumFree() != 8)
			return __LINE__;
		if (Ring.GetNumStored() != 0)
			return __LINE__;

		// Push some values
		if (!Ring.Push(10))
			return __LINE__;
		if (!Ring.Push(20))
			return __LINE__;
		if (!Ring.Push(30))
			return __LINE__;

		if (Ring.IsEmpty())
			return __LINE__;
		if (Ring.GetNumStored() != 3)
			return __LINE__;
		if (Ring.GetNumFree() != 5)
			return __LINE__;

		// Peek without removing
		int* pPeek = Ring.Peek();
		if (pPeek == nullptr || *pPeek != 10)
			return __LINE__;

		// Pop values
		int Value = 0;
		if (!Ring.Pop(Value) || Value != 10)
			return __LINE__;
		if (!Ring.Pop(Value) || Value != 20)
			return __LINE__;
		if (!Ring.Pop(Value) || Value != 30)
			return __LINE__;

		// Should be empty now
		if (!Ring.IsEmpty())
			return __LINE__;
		if (Ring.Pop(Value))
			return __LINE__;

		Ring.ReleaseMemory();
	}

	// Test wrapping behavior
	{
		int aBuffer[4];
		FRingBuffer<int> Ring;
		Ring.SetMemory(aBuffer, 4);

		// Fill buffer
		for (int i = 0; i < 4; i++)
		{
			if (!Ring.Push(i))
				return __LINE__;
		}

		if (!Ring.IsFull())
			return __LINE__;
		if (Ring.GetNumFree() != 0)
			return __LINE__;

		// Try to push when full
		if (Ring.Push(100))
			return __LINE__;

		// Pop 2 values
		int Value = 0;
		if (!Ring.Pop(Value) || Value != 0)
			return __LINE__;
		if (!Ring.Pop(Value) || Value != 1)
			return __LINE__;

		// Push 2 more (should wrap around)
		if (!Ring.Push(10))
			return __LINE__;
		if (!Ring.Push(11))
			return __LINE__;

		if (!Ring.IsFull())
			return __LINE__;

		// Pop all and verify order
		if (!Ring.Pop(Value) || Value != 2)
			return __LINE__;
		if (!Ring.Pop(Value) || Value != 3)
			return __LINE__;
		if (!Ring.Pop(Value) || Value != 10)
			return __LINE__;
		if (!Ring.Pop(Value) || Value != 11)
			return __LINE__;

		if (!Ring.IsEmpty())
			return __LINE__;

		Ring.ReleaseMemory();
	}

	// Test Clear
	{
		int aBuffer[4];
		FRingBuffer<int> Ring;
		Ring.SetMemory(aBuffer, 4);

		Ring.Push(1);
		Ring.Push(2);
		Ring.Push(3);

		Ring.Clear();

		if (!Ring.IsEmpty())
			return __LINE__;
		if (Ring.GetNumStored() != 0)
			return __LINE__;
		if (Ring.GetNumFree() != 4)
			return __LINE__;

		Ring.ReleaseMemory();
	}

	// Test Discard
	{
		int aBuffer[4];
		FRingBuffer<int> Ring;
		Ring.SetMemory(aBuffer, 4);

		Ring.Push(10);
		Ring.Push(20);

		if (!Ring.Discard())
			return __LINE__;
		if (Ring.GetNumStored() != 1)
			return __LINE__;

		int Value = 0;
		if (!Ring.Pop(Value) || Value != 20)
			return __LINE__;

		if (Ring.Discard())
			return __LINE__;

		Ring.ReleaseMemory();
	}

	// Test const Peek
	{
		int aBuffer[4];
		FRingBuffer<int> Ring;
		Ring.SetMemory(aBuffer, 4);

		Ring.Push(42);

		const FRingBuffer<int>& ConstRing = Ring;
		const int* pPeek = ConstRing.Peek();
		if (pPeek == nullptr || *pPeek != 42)
			return __LINE__;

		// Non-const should also work
		int* pPeekMutable = Ring.Peek();
		if (pPeekMutable == nullptr || *pPeekMutable != 42)
			return __LINE__;

		Ring.ReleaseMemory();
	}

	return 0;
}
F_UNITTEST_REGISTER("FRingBuffer", "Basic", FUnitTest_FRingBuffer);

// ----------------------------------------------------------------
// Function:	FUnitTest_FRingBufferInplace
// Description:	Test FRingBufferInplace with stack allocation
// ----------------------------------------------------------------
static int FUnitTest_FRingBufferInplace()
{
	// Test basic operations
	{
		FRingBufferInplace<int, 8> Ring;

		if (Ring.GetCapacity() != 8)
			return __LINE__;

		for (int i = 0; i < 8; i++)
		{
			if (!Ring.Push(i * 10))
				return __LINE__;
		}

		if (!Ring.IsFull())
			return __LINE__;

		for (int i = 0; i < 8; i++)
		{
			int Value = 0;
			if (!Ring.Pop(Value) || Value != i * 10)
				return __LINE__;
		}

		if (!Ring.IsEmpty())
			return __LINE__;
	}

	// Test with strings
	{
		FRingBufferInplace<FString, 4> Ring;

		Ring.Push("First");
		Ring.Push("Second");
		Ring.Push("Third");

		FString Str;
		if (!Ring.Pop(Str) || Str != "First")
			return __LINE__;
		if (!Ring.Pop(Str) || Str != "Second")
			return __LINE__;
		if (!Ring.Pop(Str) || Str != "Third")
			return __LINE__;
	}

	return 0;
}
F_UNITTEST_REGISTER("FRingBuffer", "Inplace", FUnitTest_FRingBufferInplace);

// ----------------------------------------------------------------
// Function:	FUnitTest_FRingBufferHeap
// Description:	Test FRingBufferHeap with heap allocation
// ----------------------------------------------------------------
static int FUnitTest_FRingBufferHeap()
{
	// Test basic operations
	{
		FRingBufferHeap<int> Ring;
		Ring.Alloc(16);

		if (Ring.GetCapacity() != 16)
			return __LINE__;

		for (int i = 0; i < 16; i++)
		{
			if (!Ring.Push(i))
				return __LINE__;
		}

		if (!Ring.IsFull())
			return __LINE__;

		Ring.Clear();

		if (!Ring.IsEmpty())
			return __LINE__;

		Ring.Free();
	}

	// Test double Free (should be safe)
	{
		FRingBufferHeap<int> Ring;
		Ring.Alloc(8);
		Ring.Free();
		Ring.Free(); // Should not crash
	}

	// Test destructor cleanup
	{
		FRingBufferHeap<FString>* pRing = new FRingBufferHeap<FString>();
		pRing->Alloc(4);
		pRing->Push("Test");
		delete pRing; // Should clean up properly
	}

	return 0;
}
F_UNITTEST_REGISTER("FRingBuffer", "Heap", FUnitTest_FRingBufferHeap);

// ----------------------------------------------------------------
// Function:	FUnitTest_FRingBufferMove
// Description:	Test move semantics
// ----------------------------------------------------------------
static int FUnitTest_FRingBufferMove()
{
	// Test move with custom class
	{
		FRingBufferInplace<FRingBufferTester, 8> Ring;

		// Push with copy
		FRingBufferTester Obj1(100);
		if (!Ring.Push(Obj1))
			return __LINE__;
		if (!Obj1.IsValid())
			return __LINE__;

		// Push with move
		FRingBufferTester Obj2(200);
		if (!Ring.Push(FMove(Obj2)))
			return __LINE__;
		if (Obj2.IsValid())
			return __LINE__;

		// Pop and verify
		FRingBufferTester Result;
		if (!Ring.Pop(Result) || Result.GetValue() != 100)
			return __LINE__;
		if (!Ring.Pop(Result) || Result.GetValue() != 200)
			return __LINE__;
	}

	// Test move with strings
	{
		FRingBufferInplace<FString, 4> Ring;

		const char* TestStr = "Hello World This Is A Long String That Should Not Use Small String Optimization";
		FString Str1 = TestStr;
		Ring.Push(FMove(Str1));
		// Note: Don't test Str1.IsEmpty() - framework strings might use SSO or other optimizations
		// that don't guarantee empty state after move

		FString Str2;
		Ring.Pop(Str2);
		if (Str2 != TestStr)
			return __LINE__;
	}

	return 0;
}
F_UNITTEST_REGISTER("FRingBuffer", "Move", FUnitTest_FRingBufferMove);

// ----------------------------------------------------------------
// Function:	FUnitTest_FRingBufferEdgeCases
// Description:	Test edge cases and boundary conditions
// ----------------------------------------------------------------
static int FUnitTest_FRingBufferEdgeCases()
{
	// Test minimum capacity (2)
	{
		FRingBufferInplace<int, 2> Ring;

		if (Ring.GetCapacity() != 2)
			return __LINE__;

		if (!Ring.Push(1))
			return __LINE__;
		if (!Ring.Push(2))
			return __LINE__;
		if (Ring.Push(3))
			return __LINE__;

		int Value = 0;
		if (!Ring.Pop(Value) || Value != 1)
			return __LINE__;
		if (!Ring.Push(3))
			return __LINE__;
		if (!Ring.Pop(Value) || Value != 2)
			return __LINE__;
		if (!Ring.Pop(Value) || Value != 3)
			return __LINE__;
	}

	// Test peek on empty buffer
	{
		FRingBufferInplace<int, 4> Ring;

		if (Ring.Peek() != nullptr)
			return __LINE__;

		const FRingBufferInplace<int, 4>& ConstRing = Ring;
		if (ConstRing.Peek() != nullptr)
			return __LINE__;
	}

	// Test many operations to verify wrapping
	{
		FRingBufferInplace<int, 8> Ring;

		for (int i = 0; i < 100; i++)
		{
			if (!Ring.Push(i))
				return __LINE__;

			int Value = 0;
			if (!Ring.Pop(Value) || Value != i)
				return __LINE__;
		}

		if (!Ring.IsEmpty())
			return __LINE__;
	}

	// Test alternating push/pop patterns
	{
		FRingBufferInplace<int, 4> Ring;

		for (int i = 0; i < 50; i++)
		{
			// Push 2
			if (!Ring.Push(i * 2))
				return __LINE__;
			if (!Ring.Push(i * 2 + 1))
				return __LINE__;

			// Pop 2
			int Value = 0;
			if (!Ring.Pop(Value) || Value != i * 2)
				return __LINE__;
			if (!Ring.Pop(Value) || Value != i * 2 + 1)
				return __LINE__;
		}
	}

	return 0;
}
F_UNITTEST_REGISTER("FRingBuffer", "EdgeCases", FUnitTest_FRingBufferEdgeCases);

// ----------------------------------------------------------------
// Function:	FUnitTest_FSPSCCircularBuffer
// Description:	Test basic write/read and ReadLast semantics
// ----------------------------------------------------------------
static int FUnitTest_FSPSCCircularBuffer()
{
	// Basic write and ReadLast
	{
		std::atomic<int> aBuffer[8];
		FSPSCCircularBuffer<int> Buf;
		Buf.SetMemory(aBuffer, 8);

		if (Buf.GetCapacity() != 8)
			return __LINE__;
		if (Buf.GetWriteCount() != 0)
			return __LINE__;

		// ReadLast should fail before anything is written
		int aDest[4] = {};
		if (Buf.ReadLast(aDest, 1))
			return __LINE__;

		// Write 4 elements
		const int aSrc[4] = { 10, 20, 30, 40 };
		Buf.Write(aSrc, 4);

		if (Buf.GetWriteCount() != 4)
			return __LINE__;

		// ReadLast(4) should return the 4 elements in order
		if (!Buf.ReadLast(aDest, 4))
			return __LINE__;
		if (aDest[0] != 10 || aDest[1] != 20 || aDest[2] != 30 || aDest[3] != 40)
			return __LINE__;

		// ReadLast(2) should return only the most recent 2
		if (!Buf.ReadLast(aDest, 2))
			return __LINE__;
		if (aDest[0] != 30 || aDest[1] != 40)
			return __LINE__;

		// ReadLast(5) should fail — only 4 written so far
		if (Buf.ReadLast(aDest, 5))
			return __LINE__;

		Buf.ReleaseMemory();
	}

	// Write count is monotonically increasing
	{
		std::atomic<int> aBuffer[4];
		FSPSCCircularBuffer<int> Buf;
		Buf.SetMemory(aBuffer, 4);

		const int aBatch[4] = { 1, 2, 3, 4 };
		Buf.Write(aBatch, 4);
		if (Buf.GetWriteCount() != 4)
			return __LINE__;

		Buf.Write(aBatch, 4);
		if (Buf.GetWriteCount() != 8)
			return __LINE__;

		Buf.ReleaseMemory();
	}

	// Write wraps around: overwrite old data, ReadLast sees newest elements
	{
		std::atomic<int> aBuffer[4];
		FSPSCCircularBuffer<int> Buf;
		Buf.SetMemory(aBuffer, 4);

		// Write 6 elements into a capacity-4 buffer (wraps twice)
		const int aSrc[6] = { 1, 2, 3, 4, 5, 6 };
		Buf.Write(aSrc, 6);

		// Most recent 4 should be 3, 4, 5, 6
		int aDest[4] = {};
		if (!Buf.ReadLast(aDest, 4))
			return __LINE__;
		if (aDest[0] != 3 || aDest[1] != 4 || aDest[2] != 5 || aDest[3] != 6)
			return __LINE__;

		Buf.ReleaseMemory();
	}

	// Multiple sequential writes compose correctly
	{
		std::atomic<int> aBuffer[8];
		FSPSCCircularBuffer<int> Buf;
		Buf.SetMemory(aBuffer, 8);

		const int aBatch1[3] = { 1, 2, 3 };
		const int aBatch2[3] = { 4, 5, 6 };
		Buf.Write(aBatch1, 3);
		Buf.Write(aBatch2, 3);

		if (Buf.GetWriteCount() != 6)
			return __LINE__;

		int aDest[6] = {};
		if (!Buf.ReadLast(aDest, 6))
			return __LINE__;
		if (aDest[0] != 1 || aDest[1] != 2 || aDest[2] != 3 || aDest[3] != 4 || aDest[4] != 5 || aDest[5] != 6)
			return __LINE__;

		Buf.ReleaseMemory();
	}

	// ReleaseMemory resets write count
	{
		std::atomic<int> aBuffer[4];
		FSPSCCircularBuffer<int> Buf;
		Buf.SetMemory(aBuffer, 4);

		const int aSrc[2] = { 7, 8 };
		Buf.Write(aSrc, 2);
		if (Buf.GetWriteCount() != 2)
			return __LINE__;

		Buf.ReleaseMemory();
		if (Buf.GetWriteCount() != 0)
			return __LINE__;
	}

	return 0;
}
F_UNITTEST_REGISTER("FSPSCCircularBuffer", "Basic", FUnitTest_FSPSCCircularBuffer);

// ----------------------------------------------------------------
// Function:	FUnitTest_FSPSCCircularBufferHeap
// Description:	Test heap allocation variant
// ----------------------------------------------------------------
static int FUnitTest_FSPSCCircularBufferHeap()
{
	// Basic alloc / write / read
	{
		FSPSCCircularBufferHeap<int> Buf;
		Buf.Alloc(8);

		if (Buf.GetCapacity() != 8)
			return __LINE__;

		const int aSrc[4] = { 10, 20, 30, 40 };
		Buf.Write(aSrc, 4);

		int aDest[4] = {};
		if (!Buf.ReadLast(aDest, 4))
			return __LINE__;
		if (aDest[0] != 10 || aDest[1] != 20 || aDest[2] != 30 || aDest[3] != 40)
			return __LINE__;

		Buf.Free();
	}

	// Double Free should be safe
	{
		FSPSCCircularBufferHeap<int> Buf;
		Buf.Alloc(4);
		Buf.Free();
		Buf.Free(); // Must not crash
	}

	// Destructor cleans up
	{
		FSPSCCircularBufferHeap<int>* pBuf = new FSPSCCircularBufferHeap<int>();
		pBuf->Alloc(4);
		const int aSrc[2] = { 1, 2 };
		pBuf->Write(aSrc, 2);
		delete pBuf; // Must not leak or crash
	}

	return 0;
}
F_UNITTEST_REGISTER("FSPSCCircularBuffer", "Heap", FUnitTest_FSPSCCircularBufferHeap);

