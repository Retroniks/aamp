// ----------------------------------------------------------------
// File: netdrv.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/types/sharedptr.h>
#include <framework/driver/devicedriver.h>

class FString;
class FNetSocketTCP;
class FNetSocketUDP;

// ----------------------------------------------------------------
// Enum:		ENetSocketOption
// Description:	Socket option flags
// ----------------------------------------------------------------
enum class ENetSocketOption
{
	ReuseAddr,			// Allow reuse of local addresses
	Broadcast,			// Allow sending broadcast messages
	NoDelay,			// Disable Nagle's algorithm (TCP only)
	KeepAlive,			// Enable keep-alive probes (TCP only)
	SendBufferSize,		// Set send buffer size
	ReceiveBufferSize,	// Set receive buffer size
	Linger,				// Set linger time on close
};

// ----------------------------------------------------------------
// Enum:		ENetSocketState
// Description:	Current state of a socket
// ----------------------------------------------------------------
enum class ENetSocketState
{
	CLOSED,
	OPEN,
	BOUND,
	LISTENING,
	CONNECTING,
	CONNECTED,
	ERROR,
};

// ----------------------------------------------------------------
// Enum:		ENetShutdownMode
// Description:	Controls which direction of a connection to shut down
// ----------------------------------------------------------------
enum class ENetShutdownMode
{
	READ,			// Shutdown the receive side
	WRITE,			// Shutdown the send side
	BOTH,			// Shutdown both directions
};

// ----------------------------------------------------------------
// Enum:		ENetPollFlags
// Description:	Flags for polling socket readiness
// ----------------------------------------------------------------
enum ENetPollFlags
{
	NETPOLL_READ	= F_BIT(0),	// Ready to read
	NETPOLL_WRITE	= F_BIT(1),	// Ready to write
	NETPOLL_ERROR	= F_BIT(2),	// Error condition
};

// ----------------------------------------------------------------
// Struct:		FNetPollEntry
// Description:	Entry for polling multiple sockets
// ----------------------------------------------------------------
struct FNetPollEntry
{
	FNetSocketTCP* pTCPSocket;		// TCP socket to poll (set one, nullptr the other)
	FNetSocketUDP* pUDPSocket;		// UDP socket to poll (set one, nullptr the other)
	uint32 RequestFlags;			// ENetPollFlags: events to poll for
	uint32 ResultFlags;				// ENetPollFlags: events that occurred (set by Poll)
};

// ----------------------------------------------------------------
// Class:		FNetAddress4
// Description:	IPv4 address
// ----------------------------------------------------------------
class FNetAddress4
{
public:
	// Construct 0.0.0.0:0
	FNetAddress4();
	// Construct 0.0.0.0:port
	explicit FNetAddress4(uint16 Port);
	// Construct x.y.z.w:port
	FNetAddress4(uint8 Addr0, uint8 Addr1, uint8 Addr2, uint8 Addr3, uint16 Port);
	// Construct from hostname
	FNetAddress4(const FString& Hostname, uint16 Port);

	// Set address from x.y.z.w and port
	void Set(uint8 Addr0, uint8 Addr1, uint8 Addr2, uint8 Addr3, uint16 Port);
	// Set by hostname and port
	bool Set(const FString& Hostname, uint16 Port);

	// Returns the port number
	uint16 GetPort() const { return m_Port; }
	// Returns a specific address field
	uint8 GetAddressByte(int i) const { F_ASSERT((uint)i < 4); return m_aAddress[i]; }
	// Returns the full address as a 32-bit integer in host byte order
	uint32 GetAddress32() const;

	// Returns the address as a formatted string "x.y.z.w:port"
	FString ToString() const;

	// Returns true if this is the any address (0.0.0.0)
	bool IsAny() const;
	// Returns true if this is the loopback address (127.0.0.1)
	bool IsLoopback() const;

	// Comparison operators
	bool operator == (const FNetAddress4& Other) const;
	bool operator != (const FNetAddress4& Other) const;

	// Returns the loopback address (127.0.0.1) with the specified port
	static FNetAddress4 Loopback(uint16 Port);
	// Returns the any address (0.0.0.0) with the specified port
	static FNetAddress4 Any(uint16 Port);

private:
	uint8 m_aAddress[4];
	uint16 m_Port;
};

// ----------------------------------------------------------------
// Class:		FNetSocketUDP
// Description:	UDP socket
// ----------------------------------------------------------------
class FNetSocketUDP
{
public:
	FNetSocketUDP();
	~FNetSocketUDP();
	F_DELETE_COPY_MOVE_ASSIGN(FNetSocketUDP);

	// Open socket
	bool Open(bool bBlocking = true);
	// Close socket
	bool Close();

	// Bind to address
	bool Bind(const FNetAddress4& Address);

	// Send data to the specified address. Returns number of bytes sent, or -1 on error
	int SendTo(const void* pData, int Size, const FNetAddress4& Address);
	// Receive data and retrieve sender address. Returns number of bytes received, or -1 on error
	int ReceiveFrom(void* pBuffer, int BufferSize, FNetAddress4& rSenderAddress);
	// Peek at incoming data without consuming it. Returns number of bytes copied, or -1 on error
	int PeekFrom(void* pBuffer, int BufferSize, FNetAddress4& rSenderAddress);

	// Set a socket option with an integer value
	bool SetOption(ENetSocketOption Option, int Value);
	// Get a socket option value. Returns false on error
	bool GetOption(ENetSocketOption Option, int& rOutValue);
	// Set blocking mode (can be called after Open)
	void SetBlocking(bool bBlocking);
	// Set send timeout in milliseconds (0 = no timeout)
	bool SetSendTimeout(int Milliseconds);
	// Set receive timeout in milliseconds (0 = no timeout)
	bool SetReceiveTimeout(int Milliseconds);

	// Join a multicast group on the specified interface (use FNetAddress4::Any for default interface)
	bool JoinMulticastGroup(const FNetAddress4& GroupAddress, const FNetAddress4& InterfaceAddress);
	// Leave a multicast group
	bool LeaveMulticastGroup(const FNetAddress4& GroupAddress, const FNetAddress4& InterfaceAddress);

	// Returns true if the socket is open
	bool IsOpen() const { return m_hSocket != (puint)(~0); }
	// Returns the current socket state
	ENetSocketState GetState() const { return m_State; }
	// Returns the local address the socket is bound to
	bool GetLocalAddress(FNetAddress4& rAddress) const;
	// Returns true if data is available to read (non-blocking check)
	bool HasDataAvailable() const;
	// Returns the number of bytes available to read (0 if none, -1 on error)
	int GetBytesAvailable() const;
	// Returns the last socket error code (platform-specific)
	int GetLastError() const;
	// Returns the native socket handle for advanced operations
	puint GetNativeHandle() const { return m_hSocket; }

private:
	puint m_hSocket;
	ENetSocketState m_State;
};

// ----------------------------------------------------------------
// Class:		FNetSocketTCP
// Description:	TCP socket
// ----------------------------------------------------------------
class FNetSocketTCP
{
public:
	FNetSocketTCP();
	~FNetSocketTCP();
	F_DELETE_COPY_MOVE_ASSIGN(FNetSocketTCP);

	// Open socket
	bool Open(bool bBlocking = true);
	// Close socket
	bool Close();
	// Bind to address
	bool Bind(const FNetAddress4& Address);
	// Connect to the specified address
	bool Connect(const FNetAddress4& Address);
	// Wait for incoming connections
	bool Listen(int Backlog = -1);
	// Accept incoming connection
	FSharedPtr<FNetSocketTCP> Accept();
	// Accept incoming connection and retrieve the remote address
	FSharedPtr<FNetSocketTCP> Accept(FNetAddress4& rRemoteAddress);

	// Send data. Returns number of bytes sent, or -1 on error
	int Send(const void* pData, int Size);
	// Send all data, looping until complete, returns true if all bytes were sent. Only safe on a blocking socket, it discards the unsent remainder if the socket would block
	bool SendAll(const void* pData, int Size);
	// Receive data. Returns number of bytes received, 0 on disconnect, or -1 on error
	int Receive(void* pBuffer, int BufferSize);
	// Peek at incoming data without consuming it. Returns number of bytes copied, or -1 on error
	int Peek(void* pBuffer, int BufferSize);

	// Shut down one or both directions of the connection without closing the socket
	bool Shutdown(ENetShutdownMode Mode);

	// Set a socket option with an integer value
	bool SetOption(ENetSocketOption Option, int Value);
	// Get a socket option value. Returns false on error
	bool GetOption(ENetSocketOption Option, int& rOutValue);
	// Set blocking mode (can be called after Open)
	void SetBlocking(bool bBlocking);
	// Set send timeout in milliseconds (0 = no timeout)
	bool SetSendTimeout(int Milliseconds);
	// Set receive timeout in milliseconds (0 = no timeout)
	bool SetReceiveTimeout(int Milliseconds);

	// Returns true if the socket is open
	bool IsOpen() const { return m_hSocket != (puint)(~0); }
	// Returns the current socket state
	ENetSocketState GetState() const { return m_State; }
	// Returns the local address the socket is bound to
	bool GetLocalAddress(FNetAddress4& rAddress) const;
	// Returns the remote address the socket is connected to
	bool GetRemoteAddress(FNetAddress4& rAddress) const;
	// Returns true if data is available to read (non-blocking check)
	bool HasDataAvailable() const;
	// Returns the number of bytes available to read (0 if none, -1 on error)
	int GetBytesAvailable() const;
	// Returns the last socket error code (platform-specific)
	int GetLastError() const;
	// Returns true if the last operation failed only because it would have blocked, only meaningful straight after a call that reported failure
	bool GetLastErrorWouldBlock() const;
	// Returns the native socket handle for advanced operations
	puint GetNativeHandle() const { return m_hSocket; }

private:
	// Private constructor used for accepted connections
	FNetSocketTCP(puint hSocket, ENetSocketState State);

	puint m_hSocket;
	ENetSocketState m_State;
};

// ----------------------------------------------------------------
// Class:		FNetDriver
// Description:	Network device driver
// ----------------------------------------------------------------
class FNetDriver : public FDeviceDriver
{
	F_CLASS_DECLARE(FNetDriver, FDeviceDriver);

public:
	FNetDriver();
	~FNetDriver();

	// Poll multiple sockets for readiness. Returns number of sockets with events,
	// 0 on timeout, -1 on error. TimeoutMs of -1 blocks indefinitely, 0 returns immediately
	int Poll(FNetPollEntry* pEntries, int nEntries, int TimeoutMs);
};
