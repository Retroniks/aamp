// ----------------------------------------------------------------
// File: netdrv.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include "netdrv_common.h"

F_CLASS_REGISTER_EX(FNetDriver, "NetDrv");

// ----------------------------------------------------------------
// Function:	FNetDriver
// Description: N/A
// ----------------------------------------------------------------
FNetDriver::FNetDriver()
{
#ifdef F_PLATFORM_WINDOWS
	WSADATA WSAData;
	const int ReturnValue = WSAStartup(MAKEWORD(2, 2), &WSAData);
	F_ASSERT_MSG(ReturnValue == 0, "WSAStartup failed");
#endif
}

// ----------------------------------------------------------------
// Function:	~FNetDriver
// Description: N/A
// ----------------------------------------------------------------
FNetDriver::~FNetDriver()
{
#ifdef F_PLATFORM_WINDOWS
	WSACleanup();
#endif
}

// ----------------------------------------------------------------
// Function:	Poll
// Description: Poll multiple sockets for readiness
// ----------------------------------------------------------------
int FNetDriver::Poll(FNetPollEntry* pEntries, int nEntries, int TimeoutMs)
{
	F_ASSERT(pEntries != nullptr && nEntries > 0);

	fd_set ReadSet, WriteSet, ErrorSet;
	FD_ZERO(&ReadSet);
	FD_ZERO(&WriteSet);
	FD_ZERO(&ErrorSet);

	puint MaxSocket = 0;

	for (int i = 0; i < nEntries; i++)
	{
		puint hSocket = (puint)(~0);

		if (pEntries[i].pTCPSocket != nullptr)
			hSocket = pEntries[i].pTCPSocket->GetNativeHandle();
		else if (pEntries[i].pUDPSocket != nullptr)
			hSocket = pEntries[i].pUDPSocket->GetNativeHandle();

		if (hSocket == (puint)(~0))
			continue;

		if (pEntries[i].RequestFlags & NETPOLL_READ)
			FD_SET(hSocket, &ReadSet);
		if (pEntries[i].RequestFlags & NETPOLL_WRITE)
			FD_SET(hSocket, &WriteSet);
		if (pEntries[i].RequestFlags & NETPOLL_ERROR)
			FD_SET(hSocket, &ErrorSet);

		if (hSocket > MaxSocket)
			MaxSocket = hSocket;

		pEntries[i].ResultFlags = 0;
	}

	timeval Tv;
	timeval* pTv = nullptr;
	if (TimeoutMs >= 0)
	{
		Tv.tv_sec = TimeoutMs / 1000;
		Tv.tv_usec = (TimeoutMs % 1000) * 1000;
		pTv = &Tv;
	}

	const int Result = select((int)(MaxSocket + 1), &ReadSet, &WriteSet, &ErrorSet, pTv);

	if (Result == SOCKET_ERROR)
		return -1;

	if (Result == 0)
		return 0;

	int nReady = 0;

	for (int i = 0; i < nEntries; i++)
	{
		puint hSocket = (puint)(~0);

		if (pEntries[i].pTCPSocket != nullptr)
			hSocket = pEntries[i].pTCPSocket->GetNativeHandle();
		else if (pEntries[i].pUDPSocket != nullptr)
			hSocket = pEntries[i].pUDPSocket->GetNativeHandle();

		if (hSocket == (puint)(~0))
			continue;

		uint32 Flags = 0;
		if (FD_ISSET(hSocket, &ReadSet))
			Flags |= NETPOLL_READ;
		if (FD_ISSET(hSocket, &WriteSet))
			Flags |= NETPOLL_WRITE;
		if (FD_ISSET(hSocket, &ErrorSet))
			Flags |= NETPOLL_ERROR;

		pEntries[i].ResultFlags = Flags;
		if (Flags != 0)
			nReady++;
	}

	return nReady;
}
