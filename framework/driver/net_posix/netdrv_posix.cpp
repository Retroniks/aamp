// ----------------------------------------------------------------
// File: netdrv_posix.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <framework/base/memory/memory.h>
#include <framework/base/system/system.h>
#include <framework/base/container/string.h>
#include <framework/network/netdrv.h>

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

#	define SOCKET_ERROR -1
#	define INVALID_SOCKET -1
#endif

F_CLASS_REGISTER_EX(FNetDriver, "NetDrv");

// ----------------------------------------------------------------
// Function:	Net_TypeConvert
// Description: FNetAddress4 -> sockaddr
// ----------------------------------------------------------------
static sockaddr Net_TypeConvert(const FNetAddress4& Addr)
{
	uint16 Port = Addr.GetPort();
	FByteSwapCPUtoBE(Port);

	sockaddr_in SockAddr;
	FMemory::Zero(&SockAddr, sizeof(sockaddr_in));
	SockAddr.sin_family = AF_INET;
	SockAddr.sin_port = Port;
#if defined F_COMPILER_CL
	SockAddr.sin_addr.S_un.S_un_b.s_b1 = Addr.GetAddressByte(0);
	SockAddr.sin_addr.S_un.S_un_b.s_b2 = Addr.GetAddressByte(1);
	SockAddr.sin_addr.S_un.S_un_b.s_b3 = Addr.GetAddressByte(2);
	SockAddr.sin_addr.S_un.S_un_b.s_b4 = Addr.GetAddressByte(3);
#else
	F_BREAKPOINT;
#endif

	return *((sockaddr*)&SockAddr);
}
/*
// ----------------------------------------------------------------
// Function:	Net_TypeConvert
// Description: sockaddr -> FNetAddress4
// ----------------------------------------------------------------
static FNetAddress4 Net_TypeConvert(sockaddr SockAddr)
{
	sockaddr_in& SockAddrIn = (sockaddr_in&)SockAddr;

	uint16 Port = SockAddrIn.sin_port;
	FByteSwapBEtoCPU(Port);

#if defined F_COMPILER_CL
	FNetAddress4 Addr(
		SockAddrIn.sin_addr.S_un.S_un_b.s_b1,
		SockAddrIn.sin_addr.S_un.S_un_b.s_b2,
		SockAddrIn.sin_addr.S_un.S_un_b.s_b3,
		SockAddrIn.sin_addr.S_un.S_un_b.s_b4,
		Port);
#else
	FNetAddress4 Addr;
	F_BREAKPOINT;
#endif

	return Addr;
}
*/
// ----------------------------------------------------------------
// Function:	Net_CheckError
// Description: N/A
// ----------------------------------------------------------------
static bool Net_CheckError(int ReturnValue, const char* pFunction, const char* pParentFunction, int LineNumber)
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

#define NET_CHECKERROR(Fn) Net_CheckError(Fn, #Fn, __FUNCTION__, __LINE__)

// ----------------------------------------------------------------
// Function:	FNetAddress4
// Description: N/A
// ----------------------------------------------------------------
FNetAddress4::FNetAddress4()
{
	Set(0, 0, 0, 0, 0);
}

// ----------------------------------------------------------------
// Function:	FNetAddress4
// Description: N/A
// ----------------------------------------------------------------
FNetAddress4::FNetAddress4(uint16 Port)
{
	Set(0, 0, 0, 0, Port);
}

// ----------------------------------------------------------------
// Function:	FNetAddress4
// Description: N/A
// ----------------------------------------------------------------
FNetAddress4::FNetAddress4(uint8 Addr0, uint8 Addr1, uint8 Addr2, uint8 Addr3, uint16 Port)
{
	Set(Addr0, Addr1, Addr2, Addr3, Port);
}

// ----------------------------------------------------------------
// Function:	FNetAddress4
// Description: N/A
// ----------------------------------------------------------------
FNetAddress4::FNetAddress4(const FString& Hostname, uint16 Port)
{
	F_VERIFY( Set(Hostname, Port) );
}

// ----------------------------------------------------------------
// Function:	Set
// Description: N/A
// ----------------------------------------------------------------
void FNetAddress4::Set(uint8 Addr0, uint8 Addr1, uint8 Addr2, uint8 Addr3, uint16 Port)
{
	m_Address[0] = Addr0;
	m_Address[1] = Addr1;
	m_Address[2] = Addr2;
	m_Address[3] = Addr3;
	m_Port = Port;
}

// ----------------------------------------------------------------
// Function:	Set
// Description: N/A
// ----------------------------------------------------------------
bool FNetAddress4::Set(const FString& Hostname, uint16 /*Port*/)
{
	addrinfo* pResult;

	if (getaddrinfo(Hostname.GetPtr(), NULL, NULL, &pResult))
		return false;

	F_BREAKPOINT; // TODO: Fix this function

#if 0
	for (addrinfo* pIt = pResult; pIt; pIt = pIt->ai_next)
	{
		if (pIt->ai_family != AF_INET ||
			pIt->ai_socktype != SOCK_STREAM ||
			pIt->ai_protocol != IPPROTO_TCP)
			continue;

		const in_addr Addr = ((sockaddr_in*)(pResult->ai_addr))->sin_addr;

		Set(Addr.S_un.S_un_b.s_b1,
			Addr.S_un.S_un_b.s_b2,
			Addr.S_un.S_un_b.s_b3,
			Addr.S_un.S_un_b.s_b4,
			Port);

		freeaddrinfo(pResult);
		return true;
	}

	//hostent* pAddr = gethostbyname(Hostname.GetPtr());

	//if (pAddr && pAddr->h_length > 0)
	//{
	//	FMemory::Copy(m_Address, pAddr->h_addr, 4);
	//	m_Port = Port;
	//	return true;
	//}
#endif

	return false;
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

// ----------------------------------------------------------------
// Function:	FNetSocketUDP
// Description: N/A
// ----------------------------------------------------------------
FNetSocketUDP::FNetSocketUDP()
{
	m_hSocket = INVALID_SOCKET;
}

// ----------------------------------------------------------------
// Function:	~FNetSocketUDP
// Description: N/A
// ----------------------------------------------------------------
FNetSocketUDP::~FNetSocketUDP()
{
	Close();
}

// ----------------------------------------------------------------
// Function:	Open
// Description: N/A
// ----------------------------------------------------------------
bool FNetSocketUDP::Open(bool bBlocking)
{
	Close();

	m_hSocket = socket(AF_INET, SOCK_DGRAM, 0);

	unsigned long Mode = bBlocking == 0;
	ioctl(m_hSocket, FIONBIO, (unsigned long*)&Mode);

	return m_hSocket != INVALID_SOCKET;
}

// ----------------------------------------------------------------
// Function:	Close
// Description: N/A
// ----------------------------------------------------------------
bool FNetSocketUDP::Close()
{
	if (m_hSocket != INVALID_SOCKET)
	{
#ifdef F_PLATFORM_WINDOWS
		closesocket(m_hSocket);
#else
		close(m_hSocket);
#endif
		shutdown(m_hSocket, 0);

		m_hSocket = INVALID_SOCKET;
		return true;
	}

	return false;
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

// ----------------------------------------------------------------
// Function:	FNetSocketTCP
// Description: N/A
// ----------------------------------------------------------------
FNetSocketTCP::FNetSocketTCP()
{
	m_hSocket = INVALID_SOCKET;
}

// ----------------------------------------------------------------
// Function:	~FNetSocketTCP
// Description: N/A
// ----------------------------------------------------------------
FNetSocketTCP::~FNetSocketTCP()
{
	Close();
}

// ----------------------------------------------------------------
// Function:	Open
// Description: N/A
// ----------------------------------------------------------------
bool FNetSocketTCP::Open(bool bBlocking)
{
	Close();

	m_hSocket = socket(AF_INET, SOCK_STREAM, 0);

	unsigned long Mode = bBlocking == 0;
	ioctl(m_hSocket, FIONBIO, (unsigned long*)&Mode);

	return m_hSocket != INVALID_SOCKET;
}

// ----------------------------------------------------------------
// Function:	Close
// Description: N/A
// ----------------------------------------------------------------
bool FNetSocketTCP::Close()
{
	if (m_hSocket != INVALID_SOCKET)
	{
#ifdef F_PLATFORM_WINDOWS
		closesocket(m_hSocket);
#else
		close(m_hSocket);
#endif
		shutdown(m_hSocket, 0);

		m_hSocket = INVALID_SOCKET;
		return true;
	}

	return false;
}

// ----------------------------------------------------------------
// Function:	Bind
// Description: N/A
// ----------------------------------------------------------------
bool FNetSocketTCP::Bind(const FNetAddress4& Address)
{
	F_ASSERT(m_hSocket != INVALID_SOCKET);
	sockaddr SockAddr = Net_TypeConvert(Address);
	return NET_CHECKERROR( bind(m_hSocket, (sockaddr*)&SockAddr, sizeof(sockaddr)) );
}

// ----------------------------------------------------------------
// Function:	Connect
// Description: N/A
// ----------------------------------------------------------------
bool FNetSocketTCP::Connect(const FNetAddress4& Address)
{
	F_ASSERT(m_hSocket != INVALID_SOCKET);
	sockaddr SockAddr = Net_TypeConvert(Address);
	return NET_CHECKERROR( connect(m_hSocket, (sockaddr*)&SockAddr, sizeof(sockaddr)) );
}

// ----------------------------------------------------------------
// Function:	Listen
// Description: N/A
// ----------------------------------------------------------------
bool FNetSocketTCP::Listen()
{
	F_ASSERT(m_hSocket != INVALID_SOCKET);
	return NET_CHECKERROR( listen(m_hSocket, SOMAXCONN) );
}

// ----------------------------------------------------------------
// Function:	Accept
// Description: N/A
// ----------------------------------------------------------------
FSharedPtr<FNetSocketTCP> FNetSocketTCP::Accept()
{
	F_ASSERT(m_hSocket != INVALID_SOCKET);
	F_ERROR_NOTIMPLEMENTED;
	return nullptr;
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

// ----------------------------------------------------------------
// Function:	FNetDriver
// Description: N/A
// ----------------------------------------------------------------
FNetDriver::FNetDriver()
{
#ifdef F_PLATFORM_WINDOWS
	WSADATA WSAData;
	int ReturnValue = WSAStartup(MAKEWORD(2, 2), &WSAData);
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
