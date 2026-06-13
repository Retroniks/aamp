// ----------------------------------------------------------------
// File: unittest_netdrv.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <framework/base/memory/memory.h>
#include <framework/base/container/string.h>
#include <framework/network/netdrv.h>
#include "unittest.h"

// ----------------------------------------------------------------
// Function:	FUnitTest_FNetAddress4
// Description:	N/A
// ----------------------------------------------------------------
static int FUnitTest_FNetAddress4()
{
	// Default constructor produces 0.0.0.0:0
	{
		const FNetAddress4 Addr;

		if (Addr.GetAddressByte(0) != 0)
			return 1;
		if (Addr.GetAddressByte(1) != 0)
			return 2;
		if (Addr.GetAddressByte(2) != 0)
			return 3;
		if (Addr.GetAddressByte(3) != 0)
			return 4;
		if (Addr.GetPort() != 0)
			return 5;
	}

	// Port-only constructor produces 0.0.0.0:port
	{
		const FNetAddress4 Addr(uint16(8080));

		if (Addr.GetAddressByte(0) != 0)
			return 6;
		if (Addr.GetPort() != 8080)
			return 7;
	}

	// Full address constructor
	{
		const FNetAddress4 Addr(192, 168, 1, 100, 443);

		if (Addr.GetAddressByte(0) != 192)
			return 8;
		if (Addr.GetAddressByte(1) != 168)
			return 9;
		if (Addr.GetAddressByte(2) != 1)
			return 10;
		if (Addr.GetAddressByte(3) != 100)
			return 11;
		if (Addr.GetPort() != 443)
			return 12;
	}

	// Set method
	{
		FNetAddress4 Addr;
		Addr.Set(10, 0, 0, 1, 9999);

		if (Addr.GetAddressByte(0) != 10)
			return 13;
		if (Addr.GetAddressByte(1) != 0)
			return 14;
		if (Addr.GetAddressByte(2) != 0)
			return 15;
		if (Addr.GetAddressByte(3) != 1)
			return 16;
		if (Addr.GetPort() != 9999)
			return 17;
	}

	// GetAddress32
	{
		const FNetAddress4 Addr(192, 168, 1, 100, 0);
		const uint32 Addr32 = Addr.GetAddress32();
		// 192.168.1.100 = (192<<24)|(168<<16)|(1<<8)|100
		const uint32 Expected = (192u << 24) | (168u << 16) | (1u << 8) | 100u;

		if (Addr32 != Expected)
			return 18;
	}

	// IsAny
	{
		const FNetAddress4 Any(0, 0, 0, 0, 80);
		const FNetAddress4 NotAny(127, 0, 0, 1, 80);

		if (!Any.IsAny())
			return 19;
		if (NotAny.IsAny())
			return 20;
	}

	// IsLoopback
	{
		const FNetAddress4 Loopback(127, 0, 0, 1, 80);
		const FNetAddress4 NotLoopback(192, 168, 0, 1, 80);

		if (!Loopback.IsLoopback())
			return 21;
		if (NotLoopback.IsLoopback())
			return 22;
	}

	// Equality operators
	{
		const FNetAddress4 Addr1(192, 168, 1, 1, 8080);
		const FNetAddress4 Addr2(192, 168, 1, 1, 8080);
		const FNetAddress4 Addr3(192, 168, 1, 2, 8080);
		const FNetAddress4 Addr4(192, 168, 1, 1, 9090);

		if (!(Addr1 == Addr2))
			return 23;
		if (Addr1 != Addr2)
			return 24;
		if (Addr1 == Addr3)
			return 25;
		if (!(Addr1 != Addr3))
			return 26;
		if (Addr1 == Addr4)
			return 27;
	}

	// Static factory methods
	{
		const FNetAddress4 Loopback = FNetAddress4::Loopback(1234);

		if (Loopback.GetAddressByte(0) != 127)
			return 28;
		if (Loopback.GetAddressByte(1) != 0)
			return 29;
		if (Loopback.GetAddressByte(2) != 0)
			return 30;
		if (Loopback.GetAddressByte(3) != 1)
			return 31;
		if (Loopback.GetPort() != 1234)
			return 32;

		const FNetAddress4 Any = FNetAddress4::Any(5678);

		if (!Any.IsAny())
			return 33;
		if (Any.GetPort() != 5678)
			return 34;
	}

	// Loopback equals manual construction
	{
		const FNetAddress4 Loopback = FNetAddress4::Loopback(80);
		const FNetAddress4 Manual(127, 0, 0, 1, 80);

		if (Loopback != Manual)
			return 35;
	}

	// Any equals default with port
	{
		const FNetAddress4 Any = FNetAddress4::Any(80);
		const FNetAddress4 Manual(0, 0, 0, 0, 80);

		if (Any != Manual)
			return 36;
	}

	return 0;
}
F_UNITTEST_REGISTER("FNetAddress4", nullptr, FUnitTest_FNetAddress4);
