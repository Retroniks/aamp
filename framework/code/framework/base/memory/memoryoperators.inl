// ----------------------------------------------------------------
// File: memoryoperators.inl
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

// SAL annotations that /analyze requires to be consistent with the declarations in <vcruntime_new.h>
#if defined F_ANALYZE && defined F_COMPILER_CL
#	define F_OPERATOR_NEW_SAL _Ret_notnull_ _Post_writable_byte_size_(Size)
#	define F_OPERATOR_NEW_NOTHROW_SAL _Ret_maybenull_ _Success_(return != NULL) _Post_writable_byte_size_(Size)
#else
#	define F_OPERATOR_NEW_SAL
#	define F_OPERATOR_NEW_NOTHROW_SAL
#endif

// ----------------------------------------------------------------
// Function:	operator new
// Description:	Allocate through FMemory and break on out of memory
// ----------------------------------------------------------------
F_OPERATOR_NEW_SAL void* operator new (size_t Size)
{
	void* pPointer = FMemory::Alloc(Size != 0 ? Size : 1);
	if (pPointer == nullptr)
		F_ERROR_OUTOFMEMORY;

	return pPointer;
}

// ----------------------------------------------------------------
// Function:	operator new[]
// Description:	Allocate an array through FMemory and break on out of memory
// ----------------------------------------------------------------
F_OPERATOR_NEW_SAL void* operator new[] (size_t Size)
{
	void* pPointer = FMemory::Alloc(Size != 0 ? Size : 1);
	if (pPointer == nullptr)
		F_ERROR_OUTOFMEMORY;

	return pPointer;
}

// ----------------------------------------------------------------
// Function:	operator new
// Description:	Aligned allocation
// ----------------------------------------------------------------
F_OPERATOR_NEW_SAL void* operator new (size_t Size, std::align_val_t Alignment)
{
	void* pPointer = FMemory::AllocAligned(Size != 0 ? Size : 1, size_t(Alignment));
	if (pPointer == nullptr)
		F_ERROR_OUTOFMEMORY;

	return pPointer;
}

// ----------------------------------------------------------------
// Function:	operator new[]
// Description:	Aligned allocation
// ----------------------------------------------------------------
F_OPERATOR_NEW_SAL void* operator new[] (size_t Size, std::align_val_t Alignment)
{
	void* pPointer = FMemory::AllocAligned(Size != 0 ? Size : 1, size_t(Alignment));
	if (pPointer == nullptr)
		F_ERROR_OUTOFMEMORY;

	return pPointer;
}

// ----------------------------------------------------------------
// Function:	operator new
// Description:	Allocation returning nullptr on failure
// ----------------------------------------------------------------
F_OPERATOR_NEW_NOTHROW_SAL void* operator new (size_t Size, const std::nothrow_t&) noexcept
{
	return FMemory::Alloc(Size != 0 ? Size : 1);
}

// ----------------------------------------------------------------
// Function:	operator new[]
// Description:	Allocation returning nullptr on failure
// ----------------------------------------------------------------
F_OPERATOR_NEW_NOTHROW_SAL void* operator new[] (size_t Size, const std::nothrow_t&) noexcept
{
	return FMemory::Alloc(Size != 0 ? Size : 1);
}

// ----------------------------------------------------------------
// Function:	operator new
// Description:	Aligned allocation returning nullptr on failure
// ----------------------------------------------------------------
F_OPERATOR_NEW_NOTHROW_SAL void* operator new (size_t Size, std::align_val_t Alignment, const std::nothrow_t&) noexcept
{
	return FMemory::AllocAligned(Size != 0 ? Size : 1, size_t(Alignment));
}

// ----------------------------------------------------------------
// Function:	operator new[]
// Description:	Aligned allocation returning nullptr on failure
// ----------------------------------------------------------------
F_OPERATOR_NEW_NOTHROW_SAL void* operator new[] (size_t Size, std::align_val_t Alignment, const std::nothrow_t&) noexcept
{
	return FMemory::AllocAligned(Size != 0 ? Size : 1, size_t(Alignment));
}

// ----------------------------------------------------------------
// Function:	operator delete
// Description:	N/A
// ----------------------------------------------------------------
void operator delete (void* pPointer) noexcept
{
	FMemory::Free(pPointer);
}

// ----------------------------------------------------------------
// Function:	operator delete[]
// Description:	N/A
// ----------------------------------------------------------------
void operator delete[] (void* pPointer) noexcept
{
	FMemory::Free(pPointer);
}

// ----------------------------------------------------------------
// Function:	operator delete
// Description:	Sized deallocation
// ----------------------------------------------------------------
void operator delete (void* pPointer, size_t) noexcept
{
	FMemory::Free(pPointer);
}

// ----------------------------------------------------------------
// Function:	operator delete[]
// Description:	Sized deallocation
// ----------------------------------------------------------------
void operator delete[] (void* pPointer, size_t) noexcept
{
	FMemory::Free(pPointer);
}

// ----------------------------------------------------------------
// Function:	operator delete
// Description:	Called when a constructor throws after nothrow new
// ----------------------------------------------------------------
void operator delete (void* pPointer, const std::nothrow_t&) noexcept
{
	FMemory::Free(pPointer);
}

// ----------------------------------------------------------------
// Function:	operator delete[]
// Description:	Called when a constructor throws after nothrow new[]
// ----------------------------------------------------------------
void operator delete[] (void* pPointer, const std::nothrow_t&) noexcept
{
	FMemory::Free(pPointer);
}

// ----------------------------------------------------------------
// Function:	operator delete
// Description:	Aligned deallocation
// ----------------------------------------------------------------
void operator delete (void* pPointer, std::align_val_t) noexcept
{
	FMemory::FreeAligned(pPointer);
}

// ----------------------------------------------------------------
// Function:	operator delete[]
// Description:	Aligned deallocation
// ----------------------------------------------------------------
void operator delete[](void* pPointer, std::align_val_t) noexcept
{
	FMemory::FreeAligned(pPointer);
}

// ----------------------------------------------------------------
// Function:	operator delete
// Description:	Sized aligned deallocation
// ----------------------------------------------------------------
void operator delete (void* pPointer, size_t, std::align_val_t) noexcept
{
	FMemory::FreeAligned(pPointer);
}

// ----------------------------------------------------------------
// Function:	operator delete[]
// Description:	Sized aligned deallocation
// ----------------------------------------------------------------
void operator delete[] (void* pPointer, size_t, std::align_val_t) noexcept
{
	FMemory::FreeAligned(pPointer);
}

// ----------------------------------------------------------------
// Function:	operator delete
// Description:	Called when a constructor throws after aligned nothrow new
// ----------------------------------------------------------------
void operator delete (void* pPointer, std::align_val_t, const std::nothrow_t&) noexcept
{
	FMemory::FreeAligned(pPointer);
}

// ----------------------------------------------------------------
// Function:	operator delete[]
// Description:	Called when a constructor throws after aligned nothrow new[]
// ----------------------------------------------------------------
void operator delete[] (void* pPointer, std::align_val_t, const std::nothrow_t&) noexcept
{
	FMemory::FreeAligned(pPointer);
}
