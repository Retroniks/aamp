// ----------------------------------------------------------------
// File: unittest_netdrv.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <framework/base/memory/memory.h>
#include <framework/base/container/string.h>
#include <framework/network/netdrv.h>
#include "unittest.h"

// Helper to ensure network driver is initialized (WSAStartup on Windows)
static FNetDriver& GetNetDriver()
{
	static FNetDriver Driver;
	return Driver;
}

// ----------------------------------------------------------------
// Function:	FUnitTest_FNetAddress4
// Description: N/A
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
F_UNITTEST_REGISTER("FNetAddress4", FUnitTest_FNetAddress4);

// ----------------------------------------------------------------
// Function:	FUnitTest_FNetSocketUDP
// Description: N/A
// ----------------------------------------------------------------
static int FUnitTest_FNetSocketUDP()
{
	GetNetDriver();

	// Open and close
	{
		FNetSocketUDP Socket;

		if (Socket.IsOpen())
			return 1;
		if (Socket.GetState() != ENetSocketState::Closed)
			return 2;

		if (!Socket.Open())
			return 3;
		if (!Socket.IsOpen())
			return 4;
		if (Socket.GetState() != ENetSocketState::Open)
			return 5;

		if (!Socket.Close())
			return 6;
		if (Socket.IsOpen())
			return 7;
		if (Socket.GetState() != ENetSocketState::Closed)
			return 8;
	}

	// Double close returns false
	{
		FNetSocketUDP Socket;

		if (!Socket.Open())
			return 9;
		if (!Socket.Close())
			return 10;
		if (Socket.Close())
			return 11;
	}

	// Bind to any address
	{
		FNetSocketUDP Socket;

		if (!Socket.Open())
			return 12;

		const FNetAddress4 Addr = FNetAddress4::Any(0);
		if (!Socket.Bind(Addr))
			return 13;
		if (Socket.GetState() != ENetSocketState::Bound)
			return 14;
	}

	// Set socket options
	{
		FNetSocketUDP Socket;

		if (!Socket.Open())
			return 15;
		if (!Socket.SetOption(ENetSocketOption::ReuseAddr, 1))
			return 16;
		if (!Socket.SetOption(ENetSocketOption::Broadcast, 1))
			return 17;
		if (!Socket.SetOption(ENetSocketOption::SendBufferSize, 65536))
			return 18;
		if (!Socket.SetOption(ENetSocketOption::ReceiveBufferSize, 65536))
			return 19;
	}

	// Destructor closes automatically
	{
		FNetSocketUDP Socket;
		if (!Socket.Open())
			return 20;
		// Socket goes out of scope and should close cleanly
	}

	// Non-blocking open
	{
		FNetSocketUDP Socket;

		if (!Socket.Open(false))
			return 21;
		if (!Socket.IsOpen())
			return 22;
	}

	// SendTo/ReceiveFrom loopback
	{
		FNetSocketUDP Sender;
		FNetSocketUDP Receiver;

		if (!Sender.Open())
			return 23;
		if (!Receiver.Open())
			return 24;

		const FNetAddress4 BindAddr = FNetAddress4::Any(0);
		if (!Receiver.Bind(BindAddr))
			return 25;

		// We need to know the actual port the receiver bound to;
		// since UDP sockets don't have GetLocalAddress, bind to a known port
		Receiver.Close();
		if (!Receiver.Open())
			return 26;
		if (!Receiver.SetOption(ENetSocketOption::ReuseAddr, 1))
			return 27;

		const FNetAddress4 ReceiveAddr = FNetAddress4::Loopback(44556);
		if (!Receiver.Bind(ReceiveAddr))
			return 28;

		const char* const pMessage = "Hello UDP";
		const int MessageLen = 9;
		const FNetAddress4 TargetAddr = FNetAddress4::Loopback(44556);
		const int BytesSent = Sender.SendTo(pMessage, MessageLen, TargetAddr);

		if (BytesSent != MessageLen)
			return 29;

		char aBuffer[256];
		FMemory::Zero(aBuffer, sizeof(aBuffer));
		FNetAddress4 SenderAddr;
		const int BytesReceived = Receiver.ReceiveFrom(aBuffer, sizeof(aBuffer), SenderAddr);

		if (BytesReceived != MessageLen)
			return 30;
		if (FMemory::Compare(aBuffer, pMessage, MessageLen) != 0)
			return 31;
	}

	return 0;
}
F_UNITTEST_REGISTER("FNetSocketUDP", FUnitTest_FNetSocketUDP);

// ----------------------------------------------------------------
// Function:	FUnitTest_FNetSocketTCP
// Description: N/A
// ----------------------------------------------------------------
static int FUnitTest_FNetSocketTCP()
{
	GetNetDriver();

	// Open and close
	{
		FNetSocketTCP Socket;

		if (Socket.IsOpen())
			return 1;
		if (Socket.GetState() != ENetSocketState::Closed)
			return 2;

		if (!Socket.Open())
			return 3;
		if (!Socket.IsOpen())
			return 4;
		if (Socket.GetState() != ENetSocketState::Open)
			return 5;

		if (!Socket.Close())
			return 6;
		if (Socket.IsOpen())
			return 7;
		if (Socket.GetState() != ENetSocketState::Closed)
			return 8;
	}

	// Double close returns false
	{
		FNetSocketTCP Socket;

		if (!Socket.Open())
			return 9;
		if (!Socket.Close())
			return 10;
		if (Socket.Close())
			return 11;
	}

	// Bind to any address
	{
		FNetSocketTCP Socket;

		if (!Socket.Open())
			return 12;

		const FNetAddress4 Addr = FNetAddress4::Any(0);
		if (!Socket.Bind(Addr))
			return 13;
		if (Socket.GetState() != ENetSocketState::Bound)
			return 14;
	}

	// Set socket options
	{
		FNetSocketTCP Socket;

		if (!Socket.Open())
			return 15;
		if (!Socket.SetOption(ENetSocketOption::ReuseAddr, 1))
			return 16;
		if (!Socket.SetOption(ENetSocketOption::NoDelay, 1))
			return 17;
		if (!Socket.SetOption(ENetSocketOption::KeepAlive, 1))
			return 18;
		if (!Socket.SetOption(ENetSocketOption::SendBufferSize, 65536))
			return 19;
		if (!Socket.SetOption(ENetSocketOption::ReceiveBufferSize, 65536))
			return 20;
		if (!Socket.SetOption(ENetSocketOption::Linger, 5))
			return 21;
	}

	// Destructor closes automatically
	{
		FNetSocketTCP Socket;
		if (!Socket.Open())
			return 22;
	}

	// Non-blocking open
	{
		FNetSocketTCP Socket;

		if (!Socket.Open(false))
			return 23;
		if (!Socket.IsOpen())
			return 24;
	}

	// Listen state transition
	{
		FNetSocketTCP Socket;

		if (!Socket.Open())
			return 25;
		if (!Socket.SetOption(ENetSocketOption::ReuseAddr, 1))
			return 26;

		const FNetAddress4 Addr = FNetAddress4::Any(0);
		if (!Socket.Bind(Addr))
			return 27;
		if (!Socket.Listen())
			return 28;
		if (Socket.GetState() != ENetSocketState::Listening)
			return 29;
	}

	// Listen with explicit backlog
	{
		FNetSocketTCP Socket;

		if (!Socket.Open())
			return 30;
		if (!Socket.SetOption(ENetSocketOption::ReuseAddr, 1))
			return 31;

		const FNetAddress4 Addr = FNetAddress4::Any(0);
		if (!Socket.Bind(Addr))
			return 32;
		if (!Socket.Listen(16))
			return 33;
	}

	// GetLocalAddress after bind
	{
		FNetSocketTCP Socket;

		if (!Socket.Open())
			return 34;
		if (!Socket.SetOption(ENetSocketOption::ReuseAddr, 1))
			return 35;

		const FNetAddress4 BindAddr = FNetAddress4::Any(0);
		if (!Socket.Bind(BindAddr))
			return 36;

		FNetAddress4 LocalAddr;
		if (!Socket.GetLocalAddress(LocalAddr))
			return 37;

		// Port should be non-zero when bound to port 0 (OS-assigned)
		if (LocalAddr.GetPort() == 0)
			return 38;
	}

	// Full TCP connect/accept/send/recv cycle
	{
		FNetSocketTCP Server;

		if (!Server.Open())
			return 39;
		if (!Server.SetOption(ENetSocketOption::ReuseAddr, 1))
			return 40;

		const FNetAddress4 ServerAddr = FNetAddress4::Loopback(0);
		if (!Server.Bind(ServerAddr))
			return 41;
		if (!Server.Listen())
			return 42;

		// Get the actual port assigned by the OS
		FNetAddress4 BoundAddr;
		if (!Server.GetLocalAddress(BoundAddr))
			return 43;
		const uint16 ServerPort = BoundAddr.GetPort();
		if (ServerPort == 0)
			return 44;

		// Connect a client
		FNetSocketTCP Client;
		if (!Client.Open())
			return 45;

		const FNetAddress4 ConnectAddr = FNetAddress4::Loopback(ServerPort);
		if (!Client.Connect(ConnectAddr))
			return 46;
		if (Client.GetState() != ENetSocketState::Connected)
			return 47;

		// Accept the connection
		FNetAddress4 RemoteAddr;
		const FSharedPtr<FNetSocketTCP> pAccepted = Server.Accept(RemoteAddr);
		if (pAccepted == nullptr)
			return 48;
		if (pAccepted->GetState() != ENetSocketState::Connected)
			return 49;

		// Remote address should be loopback
		if (!RemoteAddr.IsLoopback())
			return 50;

		// Send data from client to server
		const char* const pMessage = "Hello TCP";
		const int MessageLen = 9;
		const int BytesSent = Client.Send(pMessage, MessageLen);
		if (BytesSent != MessageLen)
			return 51;

		// Receive data on the accepted connection
		char aBuffer[256];
		FMemory::Zero(aBuffer, sizeof(aBuffer));
		const int BytesReceived = pAccepted->Receive(aBuffer, sizeof(aBuffer));
		if (BytesReceived != MessageLen)
			return 52;
		if (FMemory::Compare(aBuffer, pMessage, MessageLen) != 0)
			return 53;

		// Send data back from server to client
		const char* const pReply = "Reply";
		const int ReplyLen = 5;
		const int BytesSentReply = pAccepted->Send(pReply, ReplyLen);
		if (BytesSentReply != ReplyLen)
			return 54;

		char aReplyBuffer[256];
		FMemory::Zero(aReplyBuffer, sizeof(aReplyBuffer));
		const int BytesReceivedReply = Client.Receive(aReplyBuffer, sizeof(aReplyBuffer));
		if (BytesReceivedReply != ReplyLen)
			return 55;
		if (FMemory::Compare(aReplyBuffer, pReply, ReplyLen) != 0)
			return 56;

		// Verify GetRemoteAddress on accepted connection
		FNetAddress4 AcceptedRemote;
		if (!pAccepted->GetRemoteAddress(AcceptedRemote))
			return 57;
		if (!AcceptedRemote.IsLoopback())
			return 58;

		// Verify GetRemoteAddress on client
		FNetAddress4 ClientRemote;
		if (!Client.GetRemoteAddress(ClientRemote))
			return 59;
		if (!ClientRemote.IsLoopback())
			return 60;
		if (ClientRemote.GetPort() != ServerPort)
			return 61;
	}

	// Accept without remote address parameter
	{
		FNetSocketTCP Server;

		if (!Server.Open())
			return 62;
		if (!Server.SetOption(ENetSocketOption::ReuseAddr, 1))
			return 63;

		const FNetAddress4 Addr = FNetAddress4::Loopback(0);
		if (!Server.Bind(Addr))
			return 64;
		if (!Server.Listen())
			return 65;

		FNetAddress4 BoundAddr;
		if (!Server.GetLocalAddress(BoundAddr))
			return 66;

		FNetSocketTCP Client;
		if (!Client.Open())
			return 67;

		const FNetAddress4 ConnectAddr = FNetAddress4::Loopback(BoundAddr.GetPort());
		if (!Client.Connect(ConnectAddr))
			return 68;

		const FSharedPtr<FNetSocketTCP> pAccepted = Server.Accept();
		if (pAccepted == nullptr)
			return 69;
		if (!pAccepted->IsOpen())
			return 70;
	}

	return 0;
}
F_UNITTEST_REGISTER("FNetSocketTCP", FUnitTest_FNetSocketTCP);
