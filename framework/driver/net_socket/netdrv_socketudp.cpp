// ----------------------------------------------------------------
// File: netdrv_socketudp.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <framework/base/memory/memory.h>
#include "netdrv_common.h"

// ----------------------------------------------------------------
// Function:	FNetSocketUDP
// Description:	N/A
// ----------------------------------------------------------------
FNetSocketUDP::FNetSocketUDP()
{
	m_hSocket = INVALID_SOCKET;
	m_State = ENetSocketState::CLOSED;
}

// ----------------------------------------------------------------
// Function:	~FNetSocketUDP
// Description:	N/A
// ----------------------------------------------------------------
FNetSocketUDP::~FNetSocketUDP()
{
	Close();
}

// ----------------------------------------------------------------
// Function:	Open
// Description:	N/A
// ----------------------------------------------------------------
bool FNetSocketUDP::Open(bool bBlocking)
{
	Close();

	m_hSocket = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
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
bool FNetSocketUDP::Close()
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
// Description:	Bind to the specified address
// ----------------------------------------------------------------
bool FNetSocketUDP::Bind(const FNetAddress4& Address)
{
	F_ASSERT(m_hSocket != INVALID_SOCKET);
	const sockaddr_in SockAddr = Net_TypeConvert(Address);

	if (!NET_CHECKERROR(bind(m_hSocket, (const sockaddr*)&SockAddr, sizeof(sockaddr_in))))
		return false;

	m_State = ENetSocketState::BOUND;
	return true;
}

// ----------------------------------------------------------------
// Function:	SendTo
// Description:	Send data to specified address
// ----------------------------------------------------------------
int FNetSocketUDP::SendTo(const void* pData, int Size, const FNetAddress4& Address)
{
	F_ASSERT(m_hSocket != INVALID_SOCKET);
	F_ASSERT(pData != nullptr);
	F_ASSERT(Size > 0);

	const sockaddr_in SockAddr = Net_TypeConvert(Address);
	const int Result = sendto(m_hSocket, (const char*)pData, Size, 0, (const sockaddr*)&SockAddr, sizeof(sockaddr_in));

	if (Result == SOCKET_ERROR)
	{
		NET_CHECKERROR(Result);
		return -1;
	}

	return Result;
}

// ----------------------------------------------------------------
// Function:	SetOption
// Description:	Set a socket option
// ----------------------------------------------------------------
bool FNetSocketUDP::SetOption(ENetSocketOption Option, int Value)
{
	return Net_SetSocketOption(m_hSocket, Option, Value);
}

// ----------------------------------------------------------------
// Function:	SetBlocking
// Description:	Set the socket blocking mode
// ----------------------------------------------------------------
void FNetSocketUDP::SetBlocking(bool bBlocking)
{
	F_ASSERT(m_hSocket != INVALID_SOCKET);
	Net_SetBlocking(m_hSocket, bBlocking);
}

// ----------------------------------------------------------------
// Function:	HasDataAvailable
// Description:	Check if data is available to read (non-blocking)
// ----------------------------------------------------------------
bool FNetSocketUDP::HasDataAvailable() const
{
	return GetBytesAvailable() > 0;
}

// ----------------------------------------------------------------
// Function:	GetBytesAvailable
// Description:	Get number of bytes available to read
// ----------------------------------------------------------------
int FNetSocketUDP::GetBytesAvailable() const
{
	F_ASSERT(m_hSocket != INVALID_SOCKET);

	unsigned long BytesAvailable = 0;
	const int Result = ioctl(m_hSocket, FIONREAD, &BytesAvailable);
	
	if (Result == SOCKET_ERROR)
		return -1;
	
	return (int)BytesAvailable;
}

// ----------------------------------------------------------------
// Function:	PeekFrom
// Description:	Peek at incoming data without consuming it
// ----------------------------------------------------------------
int FNetSocketUDP::PeekFrom(void* pBuffer, int BufferSize, FNetAddress4& rSenderAddress)
{
	F_ASSERT(m_hSocket != INVALID_SOCKET);
	F_ASSERT(pBuffer != nullptr);
	F_ASSERT(BufferSize > 0);

	sockaddr_in SenderAddr;
	FMemory::Zero(&SenderAddr, sizeof(sockaddr_in));

#ifdef F_PLATFORM_WINDOWS
	int AddrLen = sizeof(sockaddr_in);
#else
	socklen_t AddrLen = sizeof(sockaddr_in);
#endif

	const int Result = recvfrom(m_hSocket, (char*)pBuffer, BufferSize, MSG_PEEK, (sockaddr*)&SenderAddr, &AddrLen);

	if (Result == SOCKET_ERROR)
	{
		NET_CHECKERROR(Result);
		return -1;
	}

	rSenderAddress = Net_TypeConvert(SenderAddr);
	return Result;
}

// ----------------------------------------------------------------
// Function:	GetOption
// Description:	Get a socket option value
// ----------------------------------------------------------------
bool FNetSocketUDP::GetOption(ENetSocketOption Option, int& rOutValue)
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
bool FNetSocketUDP::SetSendTimeout(int Milliseconds)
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
bool FNetSocketUDP::SetReceiveTimeout(int Milliseconds)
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
// Function:	JoinMulticastGroup
// Description:	Join a multicast group
// ----------------------------------------------------------------
bool FNetSocketUDP::JoinMulticastGroup(const FNetAddress4& GroupAddress, const FNetAddress4& InterfaceAddress)
{
	F_ASSERT(m_hSocket != INVALID_SOCKET);

	ip_mreq MReq;
	FMemory::Zero(&MReq, sizeof(ip_mreq));

	const sockaddr_in GroupAddr = Net_TypeConvert(GroupAddress);
	const sockaddr_in IfaceAddr = Net_TypeConvert(InterfaceAddress);
	MReq.imr_multiaddr = GroupAddr.sin_addr;
	MReq.imr_interface = IfaceAddr.sin_addr;

	return NET_CHECKERROR(setsockopt(m_hSocket, IPPROTO_IP, IP_ADD_MEMBERSHIP, (const char*)&MReq, sizeof(MReq)));
}

// ----------------------------------------------------------------
// Function:	LeaveMulticastGroup
// Description:	Leave a multicast group
// ----------------------------------------------------------------
bool FNetSocketUDP::LeaveMulticastGroup(const FNetAddress4& GroupAddress, const FNetAddress4& InterfaceAddress)
{
	F_ASSERT(m_hSocket != INVALID_SOCKET);

	ip_mreq MReq;
	FMemory::Zero(&MReq, sizeof(ip_mreq));

	const sockaddr_in GroupAddr = Net_TypeConvert(GroupAddress);
	const sockaddr_in IfaceAddr = Net_TypeConvert(InterfaceAddress);
	MReq.imr_multiaddr = GroupAddr.sin_addr;
	MReq.imr_interface = IfaceAddr.sin_addr;

	return NET_CHECKERROR(setsockopt(m_hSocket, IPPROTO_IP, IP_DROP_MEMBERSHIP, (const char*)&MReq, sizeof(MReq)));
}

// ----------------------------------------------------------------
// Function:	GetLocalAddress
// Description:	Get the local address the socket is bound to
// ----------------------------------------------------------------
bool FNetSocketUDP::GetLocalAddress(FNetAddress4& rAddress) const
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
// Function:	GetLastError
// Description:	Returns the last socket error code
// ----------------------------------------------------------------
int FNetSocketUDP::GetLastError() const
{
	return Net_GetLastError();
}
