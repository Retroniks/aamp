// ----------------------------------------------------------------
// File: netdrv_sockettcp.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <framework/base/memory/memory.h>
#include "netdrv_common.h"

// ----------------------------------------------------------------
// Function:	FNetSocketTCP
// Description:	Default constructor
// ----------------------------------------------------------------
FNetSocketTCP::FNetSocketTCP()
{
	m_hSocket = INVALID_SOCKET;
	m_State = ENetSocketState::CLOSED;
}

// ----------------------------------------------------------------
// Function:	FNetSocketTCP
// Description:	Private constructor for accepted connections
// ----------------------------------------------------------------
FNetSocketTCP::FNetSocketTCP(puint hSocket, ENetSocketState State)
{
	m_hSocket = hSocket;
	m_State = State;
}

// ----------------------------------------------------------------
// Function:	~FNetSocketTCP
// Description:	N/A
// ----------------------------------------------------------------
FNetSocketTCP::~FNetSocketTCP()
{
	Close();
}

// ----------------------------------------------------------------
// Function:	Open
// Description:	N/A
// ----------------------------------------------------------------
bool FNetSocketTCP::Open(bool bBlocking)
{
	Close();

	m_hSocket = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
	if (m_hSocket == INVALID_SOCKET)
		return false;

	Net_SetBlocking(m_hSocket, bBlocking);

	m_State = ENetSocketState::OPEN;
	return true;
}

// ----------------------------------------------------------------
// Function:	Close
// Description:	N/A
// ----------------------------------------------------------------
bool FNetSocketTCP::Close()
{
	if (m_hSocket != INVALID_SOCKET)
	{
		Net_CloseSocket(m_hSocket);
		m_hSocket = INVALID_SOCKET;
		m_State = ENetSocketState::CLOSED;
		return true;
	}

	return false;
}

// ----------------------------------------------------------------
// Function:	Bind
// Description:	N/A
// ----------------------------------------------------------------
bool FNetSocketTCP::Bind(const FNetAddress4& Address)
{
	F_ASSERT(m_hSocket != INVALID_SOCKET);
	const sockaddr_in SockAddr = Net_TypeConvert(Address);

	if (!NET_CHECKERROR(bind(m_hSocket, (const sockaddr*)&SockAddr, sizeof(sockaddr_in))))
		return false;

	m_State = ENetSocketState::BOUND;
	return true;
}

// ----------------------------------------------------------------
// Function:	Connect
// Description:	N/A
// ----------------------------------------------------------------
bool FNetSocketTCP::Connect(const FNetAddress4& Address)
{
	F_ASSERT(m_hSocket != INVALID_SOCKET);
	const sockaddr_in SockAddr = Net_TypeConvert(Address);

	if (!NET_CHECKERROR(connect(m_hSocket, (const sockaddr*)&SockAddr, sizeof(sockaddr_in))))
		return false;

	m_State = ENetSocketState::CONNECTED;
	return true;
}

// ----------------------------------------------------------------
// Function:	Listen
// Description:	N/A
// ----------------------------------------------------------------
bool FNetSocketTCP::Listen(int Backlog)
{
	F_ASSERT(m_hSocket != INVALID_SOCKET);
	const int ResolvedBacklog = (Backlog < 0) ? SOMAXCONN : Backlog;

	if (!NET_CHECKERROR(listen(m_hSocket, ResolvedBacklog)))
		return false;

	m_State = ENetSocketState::LISTENING;
	return true;
}

// ----------------------------------------------------------------
// Function:	Accept
// Description:	Accept incoming connection
// ----------------------------------------------------------------
FSharedPtr<FNetSocketTCP> FNetSocketTCP::Accept()
{
	FNetAddress4 RemoteAddress;
	return Accept(RemoteAddress);
}

// ----------------------------------------------------------------
// Function:	Accept
// Description:	Accept incoming connection with remote address
// ----------------------------------------------------------------
FSharedPtr<FNetSocketTCP> FNetSocketTCP::Accept(FNetAddress4& rRemoteAddress)
{
	F_ASSERT(m_hSocket != INVALID_SOCKET);

	sockaddr_in ClientAddr;
	FMemory::Zero(&ClientAddr, sizeof(sockaddr_in));

#ifdef F_PLATFORM_WINDOWS
	int AddrLen = sizeof(sockaddr_in);
#else
	socklen_t AddrLen = sizeof(sockaddr_in);
#endif

	const puint hClientSocket = accept(m_hSocket, (sockaddr*)&ClientAddr, &AddrLen);
	if (hClientSocket == INVALID_SOCKET)
		return nullptr;

	rRemoteAddress = Net_TypeConvert(ClientAddr);

	FNetSocketTCP* const pSocket = new FNetSocketTCP(hClientSocket, ENetSocketState::CONNECTED);
	return FSharedPtr<FNetSocketTCP>(pSocket);
}

// ----------------------------------------------------------------
// Function:	Send
// Description:	Send data over connected socket
// ----------------------------------------------------------------
int FNetSocketTCP::Send(const void* pData, int Size)
{
	F_ASSERT(m_hSocket != INVALID_SOCKET);
	F_ASSERT(pData != nullptr);
	F_ASSERT(Size > 0);

	const int Result = send(m_hSocket, (const char*)pData, Size, 0);

	if (Result == SOCKET_ERROR)
	{
		// A full send buffer on a non-blocking socket is an expected outcome rather than an error
		if (!Net_GetLastErrorWouldBlock())
			NET_CHECKERROR(Result);

		return -1;
	}

	return Result;
}

// ----------------------------------------------------------------
// Function:	SendAll
// Description:	Send all data, looping until complete
// ----------------------------------------------------------------
bool FNetSocketTCP::SendAll(const void* pData, int Size)
{
	F_ASSERT(m_hSocket != INVALID_SOCKET);
	F_ASSERT(pData != nullptr);
	F_ASSERT(Size > 0);

	const char* pCursor = (const char*)pData;
	int Remaining = Size;

	while (Remaining > 0)
	{
		const int Sent = send(m_hSocket, pCursor, Remaining, 0);

		if (Sent == SOCKET_ERROR)
		{
			NET_CHECKERROR(Sent);
			return false;
		}

		if (Sent == 0)
			return false;

		pCursor += Sent;
		Remaining -= Sent;
	}

	return true;
}

// ----------------------------------------------------------------
// Function:	Receive
// Description:	Receive data from connected socket
// ----------------------------------------------------------------
int FNetSocketTCP::Receive(void* pBuffer, int BufferSize)
{
	F_ASSERT(m_hSocket != INVALID_SOCKET);
	F_ASSERT(pBuffer != nullptr);
	F_ASSERT(BufferSize > 0);

	const int Result = recv(m_hSocket, (char*)pBuffer, BufferSize, 0);

	if (Result == SOCKET_ERROR)
	{
		// Nothing pending on a non-blocking socket is an expected outcome rather than an error
		if (!Net_GetLastErrorWouldBlock())
			NET_CHECKERROR(Result);

		return -1;
	}

	return Result;
}

// ----------------------------------------------------------------
// Function:	Peek
// Description:	Peek at incoming data without consuming it
// ----------------------------------------------------------------
int FNetSocketTCP::Peek(void* pBuffer, int BufferSize)
{
	F_ASSERT(m_hSocket != INVALID_SOCKET);
	F_ASSERT(pBuffer != nullptr);
	F_ASSERT(BufferSize > 0);

	const int Result = recv(m_hSocket, (char*)pBuffer, BufferSize, MSG_PEEK);

	if (Result == SOCKET_ERROR)
	{
		NET_CHECKERROR(Result);
		return -1;
	}

	return Result;
}

// ----------------------------------------------------------------
// Function:	Shutdown
// Description:	Shut down one or both directions of the connection
// ----------------------------------------------------------------
bool FNetSocketTCP::Shutdown(ENetShutdownMode Mode)
{
	F_ASSERT(m_hSocket != INVALID_SOCKET);

	int How;
	switch (Mode)
	{
#ifdef F_PLATFORM_WINDOWS
		case ENetShutdownMode::READ:	How = SD_RECEIVE;	break;
		case ENetShutdownMode::WRITE:	How = SD_SEND;		break;
		case ENetShutdownMode::BOTH:	How = SD_BOTH;		break;
#else
		case ENetShutdownMode::READ:	How = SHUT_RD;		break;
		case ENetShutdownMode::WRITE:	How = SHUT_WR;		break;
		case ENetShutdownMode::BOTH:	How = SHUT_RDWR;	break;
#endif
		default: return false;
	}

	return NET_CHECKERROR(shutdown(m_hSocket, How));
}

// ----------------------------------------------------------------
// Function:	SetOption
// Description:	Set a socket option
// ----------------------------------------------------------------
bool FNetSocketTCP::SetOption(ENetSocketOption Option, int Value)
{
	return Net_SetSocketOption(m_hSocket, Option, Value);
}

// ----------------------------------------------------------------
// Function:	GetOption
// Description:	Get a socket option value
// ----------------------------------------------------------------
bool FNetSocketTCP::GetOption(ENetSocketOption Option, int& rOutValue)
{
	F_ASSERT(m_hSocket != INVALID_SOCKET);

	int Level = SOL_SOCKET;
	int OptName = 0;

	switch (Option)
	{
		case ENetSocketOption::ReuseAddr:		OptName = SO_REUSEADDR;		break;
		case ENetSocketOption::Broadcast:		OptName = SO_BROADCAST;		break;
		case ENetSocketOption::NoDelay:			Level = IPPROTO_TCP; OptName = TCP_NODELAY; break;
		case ENetSocketOption::KeepAlive:		OptName = SO_KEEPALIVE;		break;
		case ENetSocketOption::SendBufferSize:	OptName = SO_SNDBUF;		break;
		case ENetSocketOption::ReceiveBufferSize: OptName = SO_RCVBUF;		break;
		case ENetSocketOption::Linger:
		{
			linger LingerOpt;
#ifdef F_PLATFORM_WINDOWS
			int OptLen = sizeof(LingerOpt);
#else
			socklen_t OptLen = sizeof(LingerOpt);
#endif
			if (getsockopt(m_hSocket, SOL_SOCKET, SO_LINGER, (char*)&LingerOpt, &OptLen) == SOCKET_ERROR)
				return false;
			rOutValue = LingerOpt.l_onoff ? (int)LingerOpt.l_linger : 0;
			return true;
		}
	}

#ifdef F_PLATFORM_WINDOWS
	int OptLen = sizeof(rOutValue);
#else
	socklen_t OptLen = sizeof(rOutValue);
#endif
	return getsockopt(m_hSocket, Level, OptName, (char*)&rOutValue, &OptLen) != SOCKET_ERROR;
}

// ----------------------------------------------------------------
// Function:	SetSendTimeout
// Description:	Set send timeout in milliseconds
// ----------------------------------------------------------------
bool FNetSocketTCP::SetSendTimeout(int Milliseconds)
{
	F_ASSERT(m_hSocket != INVALID_SOCKET);

#ifdef F_PLATFORM_WINDOWS
	DWORD Timeout = (DWORD)Milliseconds;
	return setsockopt(m_hSocket, SOL_SOCKET, SO_SNDTIMEO, (const char*)&Timeout, sizeof(Timeout)) != SOCKET_ERROR;
#else
	timeval Tv;
	Tv.tv_sec = Milliseconds / 1000;
	Tv.tv_usec = (Milliseconds % 1000) * 1000;
	return setsockopt(m_hSocket, SOL_SOCKET, SO_SNDTIMEO, (const char*)&Tv, sizeof(Tv)) != SOCKET_ERROR;
#endif
}

// ----------------------------------------------------------------
// Function:	SetReceiveTimeout
// Description:	Set receive timeout in milliseconds
// ----------------------------------------------------------------
bool FNetSocketTCP::SetReceiveTimeout(int Milliseconds)
{
	F_ASSERT(m_hSocket != INVALID_SOCKET);

#ifdef F_PLATFORM_WINDOWS
	DWORD Timeout = (DWORD)Milliseconds;
	return setsockopt(m_hSocket, SOL_SOCKET, SO_RCVTIMEO, (const char*)&Timeout, sizeof(Timeout)) != SOCKET_ERROR;
#else
	timeval Tv;
	Tv.tv_sec = Milliseconds / 1000;
	Tv.tv_usec = (Milliseconds % 1000) * 1000;
	return setsockopt(m_hSocket, SOL_SOCKET, SO_RCVTIMEO, (const char*)&Tv, sizeof(Tv)) != SOCKET_ERROR;
#endif
}

// ----------------------------------------------------------------
// Function:	GetLocalAddress
// Description:	Get the local address the socket is bound to
// ----------------------------------------------------------------
bool FNetSocketTCP::GetLocalAddress(FNetAddress4& rAddress) const
{
	F_ASSERT(m_hSocket != INVALID_SOCKET);

	sockaddr_in SockAddr;
	FMemory::Zero(&SockAddr, sizeof(sockaddr_in));

#ifdef F_PLATFORM_WINDOWS
	int AddrLen = sizeof(sockaddr_in);
#else
	socklen_t AddrLen = sizeof(sockaddr_in);
#endif

	if (getsockname(m_hSocket, (sockaddr*)&SockAddr, &AddrLen) == SOCKET_ERROR)
		return false;

	rAddress = Net_TypeConvert(SockAddr);
	return true;
}

// ----------------------------------------------------------------
// Function:	GetRemoteAddress
// Description:	Get the remote address the socket is connected to
// ----------------------------------------------------------------
bool FNetSocketTCP::GetRemoteAddress(FNetAddress4& rAddress) const
{
	F_ASSERT(m_hSocket != INVALID_SOCKET);

	sockaddr_in SockAddr;
	FMemory::Zero(&SockAddr, sizeof(sockaddr_in));

#ifdef F_PLATFORM_WINDOWS
	int AddrLen = sizeof(sockaddr_in);
#else
	socklen_t AddrLen = sizeof(sockaddr_in);
#endif

	if (getpeername(m_hSocket, (sockaddr*)&SockAddr, &AddrLen) == SOCKET_ERROR)
		return false;

	rAddress = Net_TypeConvert(SockAddr);
	return true;
}

// ----------------------------------------------------------------
// Function:	SetBlocking
// Description:	Set the socket blocking mode
// ----------------------------------------------------------------
void FNetSocketTCP::SetBlocking(bool bBlocking)
{
	F_ASSERT(m_hSocket != INVALID_SOCKET);
	Net_SetBlocking(m_hSocket, bBlocking);
}

// ----------------------------------------------------------------
// Function:	HasDataAvailable
// Description:	Check if data is available to read (non-blocking)
// ----------------------------------------------------------------
bool FNetSocketTCP::HasDataAvailable() const
{
	return GetBytesAvailable() > 0;
}

// ----------------------------------------------------------------
// Function:	GetBytesAvailable
// Description:	Get number of bytes available to read
// ----------------------------------------------------------------
int FNetSocketTCP::GetBytesAvailable() const
{
	F_ASSERT(m_hSocket != INVALID_SOCKET);

	unsigned long BytesAvailable = 0;
	const int Result = ioctl(m_hSocket, FIONREAD, &BytesAvailable);
	
	if (Result == SOCKET_ERROR)
		return -1;
	
	return (int)BytesAvailable;
}

// ----------------------------------------------------------------
// Function:	GetLastError
// Description:	Returns the last socket error code
// ----------------------------------------------------------------
int FNetSocketTCP::GetLastError() const
{
	return Net_GetLastError();
}

// ----------------------------------------------------------------
// Function:	GetLastErrorWouldBlock
// Description:	Returns true if the last operation failed only because the socket would block
// ----------------------------------------------------------------
bool FNetSocketTCP::GetLastErrorWouldBlock() const
{
	return Net_GetLastErrorWouldBlock();
}
