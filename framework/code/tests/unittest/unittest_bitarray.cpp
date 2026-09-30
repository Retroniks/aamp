// ----------------------------------------------------------------
// File: unittest_bitarray.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <framework/base/container/bitarray.h>
#include "unittest.h"

// ----------------------------------------------------------------
// Function:	FUnitTest_FBitArray
// Description:	N/A
// ----------------------------------------------------------------
static int FUnitTest_FBitArray()
{
	// Test construction
	{
		FBitArray Array(64);
		if (Array.GetNum() != 64)
			return __LINE__;
	}

	// Test default construction
	{
		FBitArray Array;
		if (Array.GetNum() != 0)
			return __LINE__;
	}

	// Test empty arrays
	{
		FBitArray Array1(0);
		if (Array1.GetNum() != 0)
			return __LINE__;

		FBitArray Array2(10);
		Array2.SetBit(5, true);
		Array2.SetNum(0);
		if (Array2.GetNum() != 0)
			return __LINE__;
		Array2.ClearBits();

		FBitArray Array3(10);
		Array3 = Array1;
		if (Array3.GetNum() != 0)
			return __LINE__;
		if (Array1 != Array2 || Array1 != Array3)
			return __LINE__;

		FBitArray Array4 = FBitArray();
		if (Array4 != Array1)
			return __LINE__;
	}

	// Test SetBit and GetBit
	{
		FBitArray Array(100);

		// All bits should be 0 initially
		for (uint i = 0; i < 100; i++)
		{
			if (Array.GetBit(i))
				return __LINE__;
		}

		// Set some bits
		Array.SetBit(0, true);
		Array.SetBit(10, true);
		Array.SetBit(50, true);
		Array.SetBit(99, true);

		// Verify set bits
		if (!Array.GetBit(0))
			return __LINE__;
		if (!Array.GetBit(10))
			return __LINE__;
		if (!Array.GetBit(50))
			return __LINE__;
		if (!Array.GetBit(99))
			return __LINE__;

		// Verify unset bits
		if (Array.GetBit(1))
			return __LINE__;
		if (Array.GetBit(11))
			return __LINE__;
		if (Array.GetBit(51))
			return __LINE__;
		if (Array.GetBit(98))
			return __LINE__;
	}

	// Test SetBit to false
	{
		FBitArray Array(100);

		// Set all bits
		for (uint i = 0; i < 100; i++)
			Array.SetBit(i, true);

		// Clear some bits
		Array.SetBit(0, false);
		Array.SetBit(50, false);
		Array.SetBit(99, false);

		// Verify cleared bits
		if (Array.GetBit(0))
			return __LINE__;
		if (Array.GetBit(50))
			return __LINE__;
		if (Array.GetBit(99))
			return __LINE__;

		// Verify remaining bits are set
		if (!Array.GetBit(1))
			return __LINE__;
		if (!Array.GetBit(49))
			return __LINE__;
		if (!Array.GetBit(51))
			return __LINE__;
		if (!Array.GetBit(98))
			return __LINE__;
	}

	// Test ClearBits
	{
		FBitArray Array(100);

		// Set all bits
		for (uint i = 0; i < 100; i++)
			Array.SetBit(i, true);

		// Clear all
		Array.ClearBits();

		// Verify all cleared
		for (uint i = 0; i < 100; i++)
		{
			if (Array.GetBit(i))
				return __LINE__;
		}
	}

	// Test SetNum
	{
		FBitArray Array(50);
		if (Array.GetNum() != 50)
			return __LINE__;

		Array.SetNum(100);
		if (Array.GetNum() != 100)
			return __LINE__;

		// All bits should be cleared
		for (uint i = 0; i < 100; i++)
		{
			if (Array.GetBit(i))
				return __LINE__;
		}
	}

	// Test copy constructor
	{
		FBitArray Array1(100);
		Array1.SetBit(10, true);
		Array1.SetBit(20, true);
		Array1.SetBit(30, true);

		FBitArray Array2 = Array1;
		if (Array2.GetNum() != 100)
			return __LINE__;
		if (!Array2.GetBit(10))
			return __LINE__;
		if (!Array2.GetBit(20))
			return __LINE__;
		if (!Array2.GetBit(30))
			return __LINE__;
		if (Array2.GetBit(40))
			return __LINE__;
	}

	// Test move constructor
	{
		FBitArray Array1(100);
		Array1.SetBit(15, true);
		Array1.SetBit(25, true);

		FBitArray Array2 = FMove(Array1);
		if (Array2.GetNum() != 100)
			return __LINE__;
		if (!Array2.GetBit(15))
			return __LINE__;
		if (!Array2.GetBit(25))
			return __LINE__;

		// Original should be empty
		if (Array1.GetNum() != 0)
			return __LINE__;
	}

	// Test copy assignment
	{
		FBitArray Array1(100);
		Array1.SetBit(5, true);
		Array1.SetBit(15, true);

		FBitArray Array2(50);
		Array2 = Array1;

		if (Array2.GetNum() != 100)
			return __LINE__;
		if (!Array2.GetBit(5))
			return __LINE__;
		if (!Array2.GetBit(15))
			return __LINE__;
	}

	// Test move assignment
	{
		FBitArray Array1(100);
		Array1.SetBit(7, true);
		Array1.SetBit(17, true);

		FBitArray Array2(50);
		Array2 = FMove(Array1);

		if (Array2.GetNum() != 100)
			return __LINE__;
		if (!Array2.GetBit(7))
			return __LINE__;
		if (!Array2.GetBit(17))
			return __LINE__;

		// Original should be empty
		if (Array1.GetNum() != 0)
			return __LINE__;
	}

	// Test equality operator
	{
		FBitArray Array1(100);
		Array1.SetBit(10, true);
		Array1.SetBit(20, true);

		FBitArray Array2(100);
		Array2.SetBit(10, true);
		Array2.SetBit(20, true);

		if (!(Array1 == Array2))
			return __LINE__;

		Array2.SetBit(30, true);
		if (Array1 == Array2)
			return __LINE__;
	}

	// Test inequality operator
	{
		FBitArray Array1(100);
		Array1.SetBit(5, true);

		FBitArray Array2(100);
		Array2.SetBit(15, true);

		if (!(Array1 != Array2))
			return __LINE__;

		Array2.SetBit(5, true);
		Array2.SetBit(15, false);

		if (Array1 != Array2)
			return __LINE__;
	}

	// Test boundary cases - single bit
	{
		FBitArray Array(1);
		if (Array.GetNum() != 1)
			return __LINE__;

		if (Array.GetBit(0))
			return __LINE__;

		Array.SetBit(0, true);
		if (!Array.GetBit(0))
			return __LINE__;
	}

	// Test boundary cases - 64 bits (single uint64)
	{
		FBitArray Array(64);

		// Set first and last bits
		Array.SetBit(0, true);
		Array.SetBit(63, true);

		if (!Array.GetBit(0))
			return __LINE__;
		if (!Array.GetBit(63))
			return __LINE__;
		if (Array.GetBit(1))
			return __LINE__;
		if (Array.GetBit(62))
			return __LINE__;
	}

	// Test boundary cases - 65 bits (two uint64s)
	{
		FBitArray Array(65);

		// Set bits across boundary
		Array.SetBit(63, true);
		Array.SetBit(64, true);

		if (!Array.GetBit(63))
			return __LINE__;
		if (!Array.GetBit(64))
			return __LINE__;
		if (Array.GetBit(62))
			return __LINE__;
	}

	// Test large bit array
	{
		const uint nBits = 10000;
		FBitArray Array(nBits);

		// Set every 10th bit
		for (uint i = 0; i < nBits; i += 10)
			Array.SetBit(i, true);

		// Verify pattern
		for (uint i = 0; i < nBits; i++)
		{
			if ((i % 10 == 0) && !Array.GetBit(i))
				return __LINE__;
			if ((i % 10 != 0) && Array.GetBit(i))
				return __LINE__;
		}
	}

	// Test alternating bit pattern
	{
		FBitArray Array(1000);

		for (uint i = 0; i < 1000; i++)
			Array.SetBit(i, i % 2 == 0);

		for (uint i = 0; i < 1000; i++)
		{
			if ((i % 2 == 0) && !Array.GetBit(i))
				return __LINE__;
			if ((i % 2 != 0) && Array.GetBit(i))
				return __LINE__;
		}
	}

	return 0;
}
F_UNITTEST_REGISTER("FBitArray", nullptr, FUnitTest_FBitArray);

// ----------------------------------------------------------------
// Function:	FUnitTest_FBitArrayStatic
// Description:	N/A
// ----------------------------------------------------------------
static int FUnitTest_FBitArrayStatic()
{
	// Test construction
	{
		FBitArrayStatic<64> Array;
		if (Array.GetNum() != 64)
			return __LINE__;
	}

	// Test SetBit and GetBit
	{
		FBitArrayStatic<100> Array;

		// All bits should be 0 initially
		for (uint i = 0; i < 100; i++)
		{
			if (Array.GetBit(i))
				return __LINE__;
		}

		// Set some bits
		Array.SetBit(0, true);
		Array.SetBit(10, true);
		Array.SetBit(50, true);
		Array.SetBit(99, true);

		// Verify set bits
		if (!Array.GetBit(0))
			return __LINE__;
		if (!Array.GetBit(10))
			return __LINE__;
		if (!Array.GetBit(50))
			return __LINE__;
		if (!Array.GetBit(99))
			return __LINE__;

		// Verify unset bits
		if (Array.GetBit(1))
			return __LINE__;
		if (Array.GetBit(11))
			return __LINE__;
	}

	// Test ClearBits
	{
		FBitArrayStatic<100> Array;

		// Set all bits
		for (uint i = 0; i < 100; i++)
			Array.SetBit(i, true);

		// Clear all
		Array.ClearBits();

		// Verify all cleared
		for (uint i = 0; i < 100; i++)
		{
			if (Array.GetBit(i))
				return __LINE__;
		}
	}

	// Test copy constructor
	{
		FBitArrayStatic<100> Array1;
		Array1.SetBit(10, true);
		Array1.SetBit(20, true);

		FBitArrayStatic<100> Array2 = Array1;
		if (!Array2.GetBit(10))
			return __LINE__;
		if (!Array2.GetBit(20))
			return __LINE__;
		if (Array2.GetBit(30))
			return __LINE__;
	}

	// Test assignment operator
	{
		FBitArrayStatic<100> Array1;
		Array1.SetBit(5, true);
		Array1.SetBit(15, true);

		FBitArrayStatic<100> Array2;
		Array2 = Array1;

		if (!Array2.GetBit(5))
			return __LINE__;
		if (!Array2.GetBit(15))
			return __LINE__;
	}

	// Test equality operator
	{
		FBitArrayStatic<100> Array1;
		Array1.SetBit(10, true);
		Array1.SetBit(20, true);

		FBitArrayStatic<100> Array2;
		Array2.SetBit(10, true);
		Array2.SetBit(20, true);

		if (!(Array1 == Array2))
			return __LINE__;

		Array2.SetBit(30, true);
		if (Array1 == Array2)
			return __LINE__;
	}

	// Test inequality operator
	{
		FBitArrayStatic<100> Array1;
		Array1.SetBit(5, true);

		FBitArrayStatic<100> Array2;
		Array2.SetBit(15, true);

		if (!(Array1 != Array2))
			return __LINE__;
	}

	// Test single bit
	{
		FBitArrayStatic<1> Array;
		if (Array.GetNum() != 1)
			return __LINE__;

		if (Array.GetBit(0))
			return __LINE__;

		Array.SetBit(0, true);
		if (!Array.GetBit(0))
			return __LINE__;
	}

	// Test 64 bits
	{
		FBitArrayStatic<64> Array;

		Array.SetBit(0, true);
		Array.SetBit(63, true);

		if (!Array.GetBit(0))
			return __LINE__;
		if (!Array.GetBit(63))
			return __LINE__;
	}

	// Test 128 bits
	{
		FBitArrayStatic<128> Array;

		Array.SetBit(0, true);
		Array.SetBit(63, true);
		Array.SetBit(64, true);
		Array.SetBit(127, true);

		if (!Array.GetBit(0))
			return __LINE__;
		if (!Array.GetBit(63))
			return __LINE__;
		if (!Array.GetBit(64))
			return __LINE__;
		if (!Array.GetBit(127))
			return __LINE__;
	}

	return 0;
}
F_UNITTEST_REGISTER("FBitArrayStatic", nullptr, FUnitTest_FBitArrayStatic);
