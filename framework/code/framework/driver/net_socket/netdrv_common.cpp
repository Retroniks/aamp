// ----------------------------------------------------------------
// File: netdrv_common.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include "netdrv_common.h"
#include <framework/base/memory/memory.h>

// ----------------------------------------------------------------
// Function:	Net_TypeConvert
// Description:	FNetAddress4 -> sockaddr_in
// ----------------------------------------------------------------
sockaddr_in Net_TypeConvert(const FNetAddress4& Addr)
{
	uint16 Port = Addr.GetPort();
	FCpu::ByteSwapCPUtoBE(Port);

	sockaddr_in SockAddr;
	FMemory::Zero(&SockAddr, sizeof(sockaddr_in));
	SockAddr.sin_family = AF_INET;
	SockAddr.sin_port = Port;
#ifdef F_PLATFORM_WINDOWS
	SockAddr.sin_addr.S_un.S_un_b.s_b1 = Addr.GetAddressByte(0);
	SockAddr.sin_addr.S_un.S_un_b.s_b2 = Addr.GetAddressByte(1);
	SockAddr.sin_addr.S_un.S_un_b.s_b3 = Addr.GetAddressByte(2);
	SockAddr.sin_addr.S_un.S_un_b.s_b4 = Addr.GetAddressByte(3);
#else
	const uint32 Addr32 =
		((uint32)Addr.GetAddressByte(0) << 0) |
		((uint32)Addr.GetAddressByte(1) << 8) |
		((uint32)Addr.GetAddressByte(2) << 16) |
		((uint32)Addr.GetAddressByte(3) << 24);
	SockAddr.sin_addr.s_addr = Addr32;
#endif

	return SockAddr;
}

// ----------------------------------------------------------------
// Function:	Net_TypeConvert
// Description:	sockaddr_in -> FNetAddress4
// ----------------------------------------------------------------
FNetAddress4 Net_TypeConvert(const sockaddr_in& SockAddr)
{
	uint16 Port = SockAddr.sin_port;
	FCpu::ByteSwapBEtoCPU(Port);

#ifdef F_PLATFORM_WINDOWS
	return FNetAddress4(
		SockAddr.sin_addr.S_un.S_un_b.s_b1,
		SockAddr.sin_addr.S_un.S_un_b.s_b2,
		SockAddr.sin_addr.S_un.S_un_b.s_b3,
		SockAddr.sin_addr.S_un.S_un_b.s_b4,
		Port);
#else
	const uint32 Addr32 = SockAddr.sin_addr.s_addr;
	return FNetAddress4(
		(uint8)(Addr32 >> 0),
		(uint8)(Addr32 >> 8),
		(uint8)(Addr32 >> 16),
		(uint8)(Addr32 >> 24),
		Port);
#endif
}

// ----------------------------------------------------------------
// Function:	Net_CheckError
// Description:	N/A
// ----------------------------------------------------------------
bool Net_CheckError(int ReturnValue, const char* pFunction, const char* pParentFunction, int LineNumber)
{
#if defined F_PLATFORM_WINDOWS && !defined F_RELEASE
	if (ReturnValue == SOCKET_ERROR)
		FLog::Print("[NetDrv] '%s' in function '%s' line %i returned error code: %i\n", pFunction, pParentFunction, LineNumber, WSAGetLastError());
#else
	(void)pFunction;
	(void)pParentFunction;
	(void)LineNumber;
#endif

	return ReturnValue != SOCKET_ERROR;
}

// ----------------------------------------------------------------
// Function:	Net_GetLastError
// Description:	Get the last socket error code
// ----------------------------------------------------------------
int Net_GetLastError()
{
#ifdef F_PLATFORM_WINDOWS
	return WSAGetLastError();
#else
	return errno;
#endif
}

// ----------------------------------------------------------------
// Function:	Net_GetLastErrorWouldBlock
// Description:	Returns true if the last socket error only means the operation would block
// ----------------------------------------------------------------
bool Net_GetLastErrorWouldBlock()
{
#ifdef F_PLATFORM_WINDOWS
	return WSAGetLastError() == WSAEWOULDBLOCK;
#else
	return errno == EWOULDBLOCK || errno == EAGAIN;
#endif
}

// ----------------------------------------------------------------
// Function:	Net_SetBlocking
// Description:	Set blocking mode on a socket
// ----------------------------------------------------------------
void Net_SetBlocking(puint hSocket, bool bBlocking)
{
	unsigned long Mode = bBlocking ? 0 : 1;
	ioctl(hSocket, FIONBIO, &Mode);
}

// ----------------------------------------------------------------
// Function:	Net_CloseSocket
// Description:	Platform-specific socket close
// ----------------------------------------------------------------
void Net_CloseSocket(puint hSocket)
{
#ifdef F_PLATFORM_WINDOWS
	shutdown(hSocket, SD_BOTH);
	closesocket(hSocket);
#else
	shutdown(hSocket, SHUT_RDWR);
	close(hSocket);
#endif
}

// ----------------------------------------------------------------
// Function:	Net_SetSocketOption
// Description:	Apply a socket option to the given socket handle
// ----------------------------------------------------------------
bool Net_SetSocketOption(puint hSocket, ENetSocketOption Option, int Value)
{
	F_ASSERT(hSocket != INVALID_SOCKET);

	int Level = SOL_SOCKET;
	int OptName = 0;

	switch (Option)
	{
		case ENetSocketOption::ReuseAddr:
			OptName = SO_REUSEADDR;
			break;
		case ENetSocketOption::Broadcast:
			OptName = SO_BROADCAST;
			break;
		case ENetSocketOption::NoDelay:
			Level = IPPROTO_TCP;
			OptName = TCP_NODELAY;
			break;
		case ENetSocketOption::KeepAlive:
			OptName = SO_KEEPALIVE;
			break;
		case ENetSocketOption::SendBufferSize:
			OptName = SO_SNDBUF;
			break;
		case ENetSocketOption::ReceiveBufferSize:
			OptName = SO_RCVBUF;
			break;
		case ENetSocketOption::Linger:
		{
			linger LingerOpt;
			LingerOpt.l_onoff = Value > 0 ? 1 : 0;
			LingerOpt.l_linger = (decltype(linger::l_linger))Value;
			return NET_CHECKERROR(setsockopt(hSocket, SOL_SOCKET, SO_LINGER, (const char*)&LingerOpt, sizeof(LingerOpt)));
		}
	}

	return NET_CHECKERROR(setsockopt(hSocket, Level, OptName, (const char*)&Value, sizeof(Value)));
}
