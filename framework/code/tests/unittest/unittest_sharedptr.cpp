// ----------------------------------------------------------------
// File: unittest_sharedptr.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <atomic>
#include <framework/base/types/sharedptr.h>
#include <framework/base/concurrency/thread.h>
#include "unittest.h"

// ----------------------------------------------------------------
// Class:		FSharedPtrTestObject
// Description:	Test object to track construction/destruction
// ----------------------------------------------------------------
class FSharedPtrTestObject
{
public:
	FSharedPtrTestObject(std::atomic<int>* pCounter) : m_pCounter(pCounter)
	{
		if (m_pCounter)
			++(*m_pCounter);
	}

	~FSharedPtrTestObject()
	{
		if (m_pCounter)
			--(*m_pCounter);
	}

	int GetValue() const { return m_Value; }
	void SetValue(int Value) { m_Value = Value; }

private:
	std::atomic<int>* m_pCounter;
	int m_Value = 42;
};

// ----------------------------------------------------------------
// Class:		FDerivedTestObject
// Description:	Derived test object for casting tests
// ----------------------------------------------------------------
class FDerivedTestObject : public FSharedPtrTestObject
{
public:
	FDerivedTestObject(std::atomic<int>* pCounter) : FSharedPtrTestObject(pCounter), m_DerivedValue(99) {}

	int GetDerivedValue() const { return m_DerivedValue; }

private:
	int m_DerivedValue;
};

// ----------------------------------------------------------------
// Struct:		FAliasedSharedPtrTestObject
// Description:	Owner with distinct objects that can be aliased
// ----------------------------------------------------------------
struct FAliasedSharedPtrTestObject
{
	explicit FAliasedSharedPtrTestObject(std::atomic<int>* pCounter) : m_pCounter(pCounter) { ++(*m_pCounter); }
	~FAliasedSharedPtrTestObject() { --(*m_pCounter); }

	std::atomic<int>* m_pCounter;
	int m_First = 42;
	int m_Second = 99;
};

// ----------------------------------------------------------------
// Struct:		FAliasedSharedPtrTestDeleter
// Description:	Tracks the pointer passed to a custom deleter
// ----------------------------------------------------------------
struct FAliasedSharedPtrTestDeleter
{
	static void Delete(const FAliasedSharedPtrTestObject* pPtr);

	static const FAliasedSharedPtrTestObject* ms_pDeleted;
	static int ms_nDeleteCount;
};

const FAliasedSharedPtrTestObject* FAliasedSharedPtrTestDeleter::ms_pDeleted = nullptr;
int FAliasedSharedPtrTestDeleter::ms_nDeleteCount = 0;

// ----------------------------------------------------------------
// Function:	Delete
// Description:	N/A
// ----------------------------------------------------------------
void FAliasedSharedPtrTestDeleter::Delete(const FAliasedSharedPtrTestObject* pPtr)
{
	ms_pDeleted = pPtr;
	++ms_nDeleteCount;
}

// ----------------------------------------------------------------
// Function:	TestBasicConstruction
// Description:	Tests basic construction and destruction
// ----------------------------------------------------------------
static int TestBasicConstruction()
{
	std::atomic<int> Counter = 0;

	// Test nullptr construction
	{
		FSharedPtr<FSharedPtrTestObject> ptr1;
		if (ptr1 != nullptr)
			return __LINE__;
		if (Counter != 0)
			return __LINE__;
	}

	// Test construction with object
	{
		FSharedPtr<FSharedPtrTestObject> ptr1(new FSharedPtrTestObject(&Counter));
		if (ptr1 == nullptr)
			return __LINE__;
		if (Counter != 1)
			return __LINE__;
		if (ptr1->GetValue() != 42)
			return __LINE__;
	}

	// Object should be destroyed
	if (Counter != 0)
		return __LINE__;

	// Test construction with New
	{
		FSharedPtr<FSharedPtrTestObject> ptr1 = FSharedPtr<FSharedPtrTestObject>::New(&Counter);
		if (ptr1 == nullptr)
			return __LINE__;
		if (Counter != 1)
			return __LINE__;
		if (ptr1->GetValue() != 42)
			return __LINE__;
	}

	if (Counter != 0)
		return __LINE__;

	return 0;
}

// ----------------------------------------------------------------
// Function:	TestCopySemantics
// Description:	Tests copy construction and assignment
// ----------------------------------------------------------------
static int TestCopySemantics()
{
	std::atomic<int> Counter = 0;

	{
		FSharedPtr<FSharedPtrTestObject> ptr1(new FSharedPtrTestObject(&Counter));
		if (Counter != 1)
			return __LINE__;
		if (ptr1.GetHardReferenceCount() != 1)
			return __LINE__;

		// Copy construction
		FSharedPtr<FSharedPtrTestObject> ptr2(ptr1);
		if (Counter != 1)
			return __LINE__;
		if (ptr1.GetHardReferenceCount() != 2)
			return __LINE__;
		if (ptr2.GetHardReferenceCount() != 2)
			return __LINE__;

		// Copy assignment
		FSharedPtr<FSharedPtrTestObject> ptr3;
		ptr3 = ptr1;
		if (Counter != 1)
			return __LINE__;
		if (ptr1.GetHardReferenceCount() != 3)
			return __LINE__;
		if (ptr3.GetHardReferenceCount() != 3)
			return __LINE__;

		// Verify all point to same object
		ptr1->SetValue(100);
		if (ptr2->GetValue() != 100)
			return __LINE__;
		if (ptr3->GetValue() != 100)
			return __LINE__;
	}

	// All destroyed
	if (Counter != 0)
		return __LINE__;

	return 0;
}

// ----------------------------------------------------------------
// Function:	TestMoveSemantics
// Description:	Tests move construction and assignment
// ----------------------------------------------------------------
static int TestMoveSemantics()
{
	std::atomic<int> Counter = 0;

	{
		FSharedPtr<FSharedPtrTestObject> ptr1(new FSharedPtrTestObject(&Counter));
		if (Counter != 1)
			return __LINE__;
		if (ptr1.GetHardReferenceCount() != 1)
			return __LINE__;

		// Move construction
		FSharedPtr<FSharedPtrTestObject> ptr2(FMove(ptr1));
		if (ptr1 != nullptr)
			return __LINE__;
		if (Counter != 1)
			return __LINE__;
		if (ptr2.GetHardReferenceCount() != 1)
			return __LINE__;

		// Move assignment
		FSharedPtr<FSharedPtrTestObject> ptr3;
		ptr3 = FMove(ptr2);
		if (ptr2 != nullptr)
			return __LINE__;
		if (Counter != 1)
			return __LINE__;
		if (ptr3.GetHardReferenceCount() != 1)
			return __LINE__;
	}

	// All destroyed
	if (Counter != 0)
		return __LINE__;

	return 0;
}

// ----------------------------------------------------------------
// Function:	TestReset
// Description:	Tests Reset functionality
// ----------------------------------------------------------------
static int TestReset()
{
	std::atomic<int> Counter = 0;

	{
		FSharedPtr<FSharedPtrTestObject> ptr1(new FSharedPtrTestObject(&Counter));
		if (Counter != 1)
			return __LINE__;

		ptr1.Reset();
		if (ptr1 != nullptr)
			return __LINE__;
		if (Counter != 0)
			return __LINE__;

		// Reset with new object
		ptr1.Reset(new FSharedPtrTestObject(&Counter));
		if (ptr1 == nullptr)
			return __LINE__;
		if (Counter != 1)
			return __LINE__;
	}

	if (Counter != 0)
		return __LINE__;

	return 0;
}

// ----------------------------------------------------------------
// Function:	TestWeakPtr
// Description:	Tests FWeakPtr functionality
// ----------------------------------------------------------------
static int TestWeakPtr()
{
	std::atomic<int> Counter = 0;

	{
		FWeakPtr<FSharedPtrTestObject> weak1;

		// Lock on empty weak pointer
		FSharedPtr<FSharedPtrTestObject> locked = weak1.Lock();
		if (locked != nullptr)
			return __LINE__;

		// Create shared pointer and weak pointer from it
		FSharedPtr<FSharedPtrTestObject> shared1(new FSharedPtrTestObject(&Counter));
		if (Counter != 1)
			return __LINE__;

		FWeakPtr<FSharedPtrTestObject> weak2(shared1);

		// Lock should succeed
		locked = weak2.Lock();
		if (locked == nullptr)
			return __LINE__;
		if (Counter != 1)
			return __LINE__;
		if (locked->GetValue() != 42)
			return __LINE__;

		// Modify through locked pointer
		locked->SetValue(200);
		if (shared1->GetValue() != 200)
			return __LINE__;

		// Release locked pointer
		locked.Reset();

		// Destroy shared pointer
		shared1.Reset();
		if (Counter != 0)
			return __LINE__;

		// Lock should now fail
		locked = weak2.Lock();
		if (locked != nullptr)
			return __LINE__;
	}

	return 0;
}

// ----------------------------------------------------------------
// Function:	TestWeakPtrCopy
// Description:	Tests FWeakPtr copy semantics
// ----------------------------------------------------------------
static int TestWeakPtrCopy()
{
	std::atomic<int> Counter = 0;

	{
		FSharedPtr<FSharedPtrTestObject> shared1(new FSharedPtrTestObject(&Counter));
		FWeakPtr<FSharedPtrTestObject> weak1(shared1);

		// Copy construction
		FWeakPtr<FSharedPtrTestObject> weak2(weak1);
		FSharedPtr<FSharedPtrTestObject> locked1 = weak1.Lock();
		FSharedPtr<FSharedPtrTestObject> locked2 = weak2.Lock();

		if (locked1 == nullptr || locked2 == nullptr)
			return __LINE__;
		if (locked1 != locked2)
			return __LINE__;

		// Copy assignment
		FWeakPtr<FSharedPtrTestObject> weak3;
		weak3 = weak1;
		FSharedPtr<FSharedPtrTestObject> locked3 = weak3.Lock();
		if (locked3 == nullptr)
			return __LINE__;
		if (locked1 != locked3)
			return __LINE__;
	}

	if (Counter != 0)
		return __LINE__;

	return 0;
}

// ----------------------------------------------------------------
// Function:	TestComparisons
// Description:	Tests comparison operators
// ----------------------------------------------------------------
static int TestComparisons()
{
	std::atomic<int> Counter = 0;

	{
		FSharedPtr<FSharedPtrTestObject> ptr1(new FSharedPtrTestObject(&Counter));
		FSharedPtr<FSharedPtrTestObject> ptr2(ptr1);
		FSharedPtr<FSharedPtrTestObject> ptr3(new FSharedPtrTestObject(&Counter));
		FSharedPtr<FSharedPtrTestObject> ptr4;

		// Test equality
		if (!(ptr1 == ptr2))
			return __LINE__;
		if (ptr1 == ptr3)
			return __LINE__;
		if (!(ptr1 != ptr3))
			return __LINE__;
		if (!(ptr4 == nullptr))
			return __LINE__;
		if (!(ptr1 != nullptr))
			return __LINE__;

		// Test with weak pointers
		FWeakPtr<FSharedPtrTestObject> weak1(ptr1);
		FWeakPtr<FSharedPtrTestObject> weak2(ptr1);
		FWeakPtr<FSharedPtrTestObject> weak3(ptr3);

		if (!(weak1 == weak2))
			return __LINE__;
		if (weak1 == weak3)
			return __LINE__;
		if (!(ptr1 == weak1))
			return __LINE__;
		if (ptr1 == weak3)
			return __LINE__;
	}

	if (Counter != 0)
		return __LINE__;

	return 0;
}

// ----------------------------------------------------------------
// Function:	TestCasting
// Description:	Tests FSafeCast
// ----------------------------------------------------------------
static int TestCasting()
{
	std::atomic<int> Counter = 0;

	{
		FSharedPtr<FDerivedTestObject> derived(new FDerivedTestObject(&Counter));
		if (Counter != 1)
			return __LINE__;
		if (derived->GetDerivedValue() != 99)
			return __LINE__;

		// Safe cast to base
		FSharedPtr<FSharedPtrTestObject> base = FSafeCast<FSharedPtrTestObject>(derived);
		if (base == nullptr)
			return __LINE__;
		if (Counter != 1)
			return __LINE__;
		if (derived.GetHardReferenceCount() != 2)
			return __LINE__;

		// Verify the base pointer works
		if (base->GetValue() != 42)
			return __LINE__;
	}

	if (Counter != 0)
		return __LINE__;

	return 0;
}

// ----------------------------------------------------------------
// Function:	TestAliasingConstruction
// Description:	Tests alias construction and assignment
// ----------------------------------------------------------------
static int TestAliasingConstruction()
{
	std::atomic<int> Counter = 0;

	{
		FSharedPtr<FAliasedSharedPtrTestObject> Owner(new FAliasedSharedPtrTestObject(&Counter));
		FSharedPtr<int> First(Owner, &Owner->m_First);
		FSharedPtr<int> Second(Owner, &Owner->m_Second);

		if (First.GetPtr() != &Owner->m_First || *First != 42)
			return __LINE__;
		if (Second.GetPtr() != &Owner->m_Second || *Second != 99)
			return __LINE__;
		if (Owner.GetHardReferenceCount() != 3)
			return __LINE__;

		First = Second;
		if (First.GetPtr() != &Owner->m_Second || Owner.GetHardReferenceCount() != 3)
			return __LINE__;

		FSharedPtr<int> Moved(Owner, &Owner->m_First);
		Moved = FMove(Second);
		if (Second != nullptr || Moved.GetPtr() != &Owner->m_Second)
			return __LINE__;
		if (Owner.GetHardReferenceCount() != 3)
			return __LINE__;
	}

	if (Counter != 0)
		return __LINE__;

	{
		FSharedPtr<FAliasedSharedPtrTestObject> Owner(new FAliasedSharedPtrTestObject(&Counter));
		int* pSecond = &Owner->m_Second;
		FSharedPtr<const int> Alias(FMove(Owner), pSecond);

		if (Owner != nullptr || Alias.GetPtr() != pSecond || *Alias != 99)
			return __LINE__;
		if (Alias.GetHardReferenceCount() != 1)
			return __LINE__;
	}

	if (Counter != 0)
		return __LINE__;

	return 0;
}

// ----------------------------------------------------------------
// Function:	TestAliasingDeletion
// Description:	Tests that aliases delete the original owner
// ----------------------------------------------------------------
static int TestAliasingDeletion()
{
	std::atomic<int> Counter = 0;

	{
		FAliasedSharedPtrTestObject Object(&Counter);
		FAliasedSharedPtrTestDeleter::ms_pDeleted = nullptr;
		FAliasedSharedPtrTestDeleter::ms_nDeleteCount = 0;

		{
			FSharedPtr<FAliasedSharedPtrTestObject> Owner(&Object, FAliasedSharedPtrTestDeleter());
			FSharedPtr<int> Alias(Owner, &Object.m_Second);
			Owner.Reset();

			if (Counter != 1 || *Alias != 99)
				return __LINE__;
		}

		if (FAliasedSharedPtrTestDeleter::ms_pDeleted != &Object)
			return __LINE__;
		if (FAliasedSharedPtrTestDeleter::ms_nDeleteCount != 1)
			return __LINE__;
	}

	if (Counter != 0)
		return __LINE__;

	return 0;
}

// ----------------------------------------------------------------
// Function:	TestAliasingWeakPtr
// Description:	Tests weak pointers to aliased objects
// ----------------------------------------------------------------
static int TestAliasingWeakPtr()
{
	std::atomic<int> Counter = 0;
	FSharedPtr<FAliasedSharedPtrTestObject> Owner(new FAliasedSharedPtrTestObject(&Counter));
	FSharedPtr<int> First(Owner, &Owner->m_First);
	FSharedPtr<int> Second(Owner, &Owner->m_Second);
	FWeakPtr<int> WeakFirst(First);
	FWeakPtr<int> WeakSecond(Second);

	WeakFirst = WeakSecond;
	FSharedPtr<int> Locked = WeakFirst.Lock();
	if (Locked.GetPtr() != &Owner->m_Second || *Locked != 99)
		return __LINE__;

	Owner.Reset();
	First.Reset();
	Second.Reset();
	if (Counter != 1 || Locked.GetHardReferenceCount() != 1)
		return __LINE__;

	Locked.Reset();
	if (Counter != 0)
		return __LINE__;
	if (WeakFirst.Lock() != nullptr || WeakSecond.Lock() != nullptr)
		return __LINE__;

	return 0;
}

// ----------------------------------------------------------------
// Struct:		FThreadTestData
// Description:	Data for threaded tests
// ----------------------------------------------------------------
struct FThreadTestData
{
	FSharedPtr<FSharedPtrTestObject> SharedPtr;
	std::atomic<int>* pCounter;
	std::atomic<int>* pReadyCount;
	std::atomic<bool>* pStart;
	std::atomic<int>* pErrorLine;
};

// ----------------------------------------------------------------
// Function:	ThreadFunc_SharedPtrCopy
// Description:	Thread function that copies shared pointers
// ----------------------------------------------------------------
static void ThreadFunc_SharedPtrCopy(FThread* pThread, void* pUserData)
{
	FThreadTestData* pData = (FThreadTestData*)pUserData;

	// Signal ready
	++(*pData->pReadyCount);

	// Wait for start signal
	while (!pData->pStart->load())
	{
		if (pThread->IsTerminating())
			return;
	}

	// Copy shared pointer many times
	for (int i = 0; i < 1000; i++)
	{
		if (pThread->IsTerminating())
			return;

		FSharedPtr<FSharedPtrTestObject> localCopy = pData->SharedPtr;

		if (localCopy == nullptr)
		{
			*pData->pErrorLine = __LINE__;
			return;
		}

		if (localCopy->GetValue() != 42)
		{
			*pData->pErrorLine = __LINE__;
			return;
		}

		// Create and destroy more copies
		FSharedPtr<FSharedPtrTestObject> temp1 = localCopy;
		FSharedPtr<FSharedPtrTestObject> temp2(localCopy);
		temp1.Reset();
		temp2 = localCopy;
	}
}

// ----------------------------------------------------------------
// Function:	ThreadFunc_WeakPtrLock
// Description:	Thread function that locks weak pointers
// ----------------------------------------------------------------
static void ThreadFunc_WeakPtrLock(FThread* pThread, void* pUserData)
{
	FThreadTestData* pData = (FThreadTestData*)pUserData;
	FWeakPtr<FSharedPtrTestObject> weak(pData->SharedPtr);

	// Signal ready
	++(*pData->pReadyCount);

	// Wait for start signal
	while (!pData->pStart->load())
	{
		if (pThread->IsTerminating())
			return;
	}

	// Lock and unlock many times
	for (int i = 0; i < 1000; i++)
	{
		if (pThread->IsTerminating())
			return;

		FSharedPtr<FSharedPtrTestObject> locked = weak.Lock();

		if (locked == nullptr)
		{
			*pData->pErrorLine = __LINE__;
			return;
		}

		if (locked->GetValue() != 42)
		{
			*pData->pErrorLine = __LINE__;
			return;
		}

		// Create more weak pointers
		FWeakPtr<FSharedPtrTestObject> weak2(locked);
		FWeakPtr<FSharedPtrTestObject> weak3 = weak2;
		FSharedPtr<FSharedPtrTestObject> locked2 = weak3.Lock();

		if (locked2 == nullptr)
		{
			*pData->pErrorLine = __LINE__;
			return;
		}
	}
}

// ----------------------------------------------------------------
// Function:	TestThreadedSharedPtr
// Description:	Tests FSharedPtr in multithreaded environment
// ----------------------------------------------------------------
static int TestThreadedSharedPtr()
{
	const int NumThreads = 8;
	FThread Threads[NumThreads];
	FThreadTestData ThreadData[NumThreads];

	std::atomic<int> Counter = 0;
	std::atomic<int> ReadyCount = 0;
	std::atomic<bool> Start = false;
	std::atomic<int> ErrorLine = 0;

	// Create shared object
	FSharedPtr<FSharedPtrTestObject> sharedObj(new FSharedPtrTestObject(&Counter));
	if (Counter != 1)
		return __LINE__;

	// Initialize thread data
	for (int i = 0; i < NumThreads; i++)
	{
		ThreadData[i].SharedPtr = sharedObj;
		ThreadData[i].pCounter = &Counter;
		ThreadData[i].pReadyCount = &ReadyCount;
		ThreadData[i].pStart = &Start;
		ThreadData[i].pErrorLine = &ErrorLine;
	}

	// Create threads
	for (int i = 0; i < NumThreads; i++)
	{
		Threads[i].Create("SharedPtrTest", ThreadFunc_SharedPtrCopy, &ThreadData[i]);
	}

	// Wait for all threads to be ready
	while (ReadyCount < NumThreads)
	{
		// Spin wait
	}

	// Start all threads
	Start = true;

	// Wait for all threads to complete
	for (int i = 0; i < NumThreads; i++)
	{
		Threads[i].Wait();
	}

	// Check for errors
	if (ErrorLine != 0)
		return ErrorLine.load();

	// Clean up thread data
	for (int i = 0; i < NumThreads; i++)
	{
		ThreadData[i].SharedPtr.Reset();
	}

	// Only the original should remain
	if (sharedObj.GetHardReferenceCount() != 1)
		return __LINE__;

	sharedObj.Reset();

	if (Counter != 0)
		return __LINE__;

	return 0;
}

// ----------------------------------------------------------------
// Function:	TestThreadedWeakPtr
// Description:	Tests FWeakPtr in multithreaded environment
// ----------------------------------------------------------------
static int TestThreadedWeakPtr()
{
	const int NumThreads = 8;
	FThread Threads[NumThreads];
	FThreadTestData ThreadData[NumThreads];

	std::atomic<int> Counter = 0;
	std::atomic<int> ReadyCount = 0;
	std::atomic<bool> Start = false;
	std::atomic<int> ErrorLine = 0;

	// Create shared object
	FSharedPtr<FSharedPtrTestObject> sharedObj(new FSharedPtrTestObject(&Counter));
	if (Counter != 1)
		return __LINE__;

	// Initialize thread data
	for (int i = 0; i < NumThreads; i++)
	{
		ThreadData[i].SharedPtr = sharedObj;
		ThreadData[i].pCounter = &Counter;
		ThreadData[i].pReadyCount = &ReadyCount;
		ThreadData[i].pStart = &Start;
		ThreadData[i].pErrorLine = &ErrorLine;
	}

	// Create threads
	for (int i = 0; i < NumThreads; i++)
	{
		Threads[i].Create("WeakPtrTest", ThreadFunc_WeakPtrLock, &ThreadData[i]);
	}

	// Wait for all threads to be ready
	while (ReadyCount < NumThreads)
	{
		// Spin wait
	}

	// Start all threads
	Start = true;

	// Wait for all threads to complete
	for (int i = 0; i < NumThreads; i++)
	{
		Threads[i].Wait();
	}

	// Check for errors
	if (ErrorLine != 0)
		return ErrorLine.load();

	// Clean up thread data
	for (int i = 0; i < NumThreads; i++)
	{
		ThreadData[i].SharedPtr.Reset();
	}

	// Only the original should remain
	if (sharedObj.GetHardReferenceCount() != 1)
		return __LINE__;

	sharedObj.Reset();

	if (Counter != 0)
		return __LINE__;

	return 0;
}

// ----------------------------------------------------------------
// Function:	TestInplace
// Description:	Tests FSharedPtr::NewInplace construction and lifetime
// ----------------------------------------------------------------
static int TestInplace()
{
	std::atomic<int> Counter = 0;

	{
		FSharedPtr<FSharedPtrTestObject> shared1 = FSharedPtr<FSharedPtrTestObject>::NewInplace(&Counter);
		if (shared1 == nullptr)
			return __LINE__;
		if (Counter != 1)
			return __LINE__;
		if (shared1->GetValue() != 42)
			return __LINE__;
		if (shared1.GetHardReferenceCount() != 1)
			return __LINE__;

		// Object is destroyed with the last shared pointer while the weak pointer keeps the storage
		FWeakPtr<FSharedPtrTestObject> weak1(shared1);
		shared1.Reset();
		if (Counter != 0)
			return __LINE__;
		if (weak1.Lock() != nullptr)
			return __LINE__;
	}

	// Convert to a shared pointer of the base class
	{
		FSharedPtr<FSharedPtrTestObject> base = FSharedPtr<FDerivedTestObject>::NewInplace(&Counter);
		if (Counter != 1)
			return __LINE__;
		if (base->GetValue() != 42)
			return __LINE__;
		if (base.GetHardReferenceCount() != 1)
			return __LINE__;
	}

	if (Counter != 0)
		return __LINE__;

	// Over-aligned object
	{
		struct alignas(64) LAligned
		{
			int m_Value = 7;
		};

		FSharedPtr<LAligned> aligned = FSharedPtr<LAligned>::NewInplace();
		if ((uintptr(aligned.GetPtr()) & 63) != 0)
			return __LINE__;
		if (aligned->m_Value != 7)
			return __LINE__;
	}

	return 0;
}

// ----------------------------------------------------------------
// Function:	FUnitTest_FSharedPtr
// Description:	Main unit test entry point
// ----------------------------------------------------------------
static int FUnitTest_FSharedPtr()
{
	int Result = 0;

	Result = TestBasicConstruction();
	if (Result != 0)
		return Result;

	Result = TestCopySemantics();
	if (Result != 0)
		return Result;

	Result = TestMoveSemantics();
	if (Result != 0)
		return Result;

	Result = TestReset();
	if (Result != 0)
		return Result;

	Result = TestWeakPtr();
	if (Result != 0)
		return Result;

	Result = TestWeakPtrCopy();
	if (Result != 0)
		return Result;

	Result = TestComparisons();
	if (Result != 0)
		return Result;

	Result = TestCasting();
	if (Result != 0)
		return Result;

	Result = TestAliasingConstruction();
	if (Result != 0)
		return Result;

	Result = TestAliasingDeletion();
	if (Result != 0)
		return Result;

	Result = TestAliasingWeakPtr();
	if (Result != 0)
		return Result;

	Result = TestThreadedSharedPtr();
	if (Result != 0)
		return Result;

	Result = TestThreadedWeakPtr();
	if (Result != 0)
		return Result;

	Result = TestInplace();
	if (Result != 0)
		return Result;

	return 0;
}
F_UNITTEST_REGISTER("FSharedPtr", nullptr, FUnitTest_FSharedPtr);
