// ----------------------------------------------------------------
// File: netdrv_common.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#ifdef F_PLATFORM_WINDOWS
#	include <framework/driver/base_win/windows_h_pre.h>
#	include <winsock2.h>
#	include <ws2tcpip.h>
#	pragma comment(lib, "Ws2_32.lib")
#	define ioctl ioctlsocket
#	include <framework/driver/base_win/windows_h_post.h>
#else
#	include <sys/types.h>
#	include <sys/socket.h>
#	include <sys/ioctl.h>
#	include <unistd.h>
#	include <netdb.h>
#	include <netinet/in.h>
#	include <netinet/tcp.h>
#	include <errno.h>

#	define SOCKET_ERROR -1
#	define INVALID_SOCKET puint(-1)
#endif

#include <framework/network/netdrv.h>

// FNetAddress4 -> sockaddr_in
sockaddr_in Net_TypeConvert(const FNetAddress4& Addr);
// sockaddr_in -> FNetAddress4
FNetAddress4 Net_TypeConvert(const sockaddr_in& SockAddr);
// Checks socket error and logs if needed
bool Net_CheckError(int ReturnValue, const char* pFunction, const char* pParentFunction, int LineNumber);
// Get the last socket error code
int Net_GetLastError();
// Returns true if the last socket error was only that the operation would block
bool Net_GetLastErrorWouldBlock();
// Set blocking mode on a socket
void Net_SetBlocking(puint hSocket, bool bBlocking);
// Platform-specific socket close
void Net_CloseSocket(puint hSocket);
// Apply a socket option to the given socket handle
bool Net_SetSocketOption(puint hSocket, ENetSocketOption Option, int Value);

#define NET_CHECKERROR(Fn) Net_CheckError(Fn, #Fn, __FUNCTION__, __LINE__)
