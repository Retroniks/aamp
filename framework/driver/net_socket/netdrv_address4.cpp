// ----------------------------------------------------------------
// File: netdrv_address4.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <framework/base/memory/memory.h>
#include <framework/base/container/string.h>
#include "netdrv_common.h"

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
	m_aAddress[0] = Addr0;
	m_aAddress[1] = Addr1;
	m_aAddress[2] = Addr2;
	m_aAddress[3] = Addr3;
	m_Port = Port;
}

// ----------------------------------------------------------------
// Function:	Set
// Description: Set address from hostname string
// ----------------------------------------------------------------
bool FNetAddress4::Set(const FString& Hostname, uint16 Port)
{
	addrinfo Hints;
	FMemory::Zero(&Hints, sizeof(addrinfo));
	Hints.ai_family = AF_INET;
	Hints.ai_socktype = SOCK_STREAM;

	addrinfo* pResult = nullptr;
	if (getaddrinfo(Hostname.GetPtr(), nullptr, &Hints, &pResult) != 0)
		return false;

	for (const addrinfo* pIt = pResult; pIt; pIt = pIt->ai_next)
	{
		if (pIt->ai_family != AF_INET)
			continue;

		const sockaddr_in* pAddr = (const sockaddr_in*)pIt->ai_addr;
		const FNetAddress4 Resolved = Net_TypeConvert(*pAddr);

		Set(Resolved.GetAddressByte(0),
			Resolved.GetAddressByte(1),
			Resolved.GetAddressByte(2),
			Resolved.GetAddressByte(3),
			Port);

		freeaddrinfo(pResult);
		return true;
	}

	freeaddrinfo(pResult);
	return false;
}

// ----------------------------------------------------------------
// Function:	GetAddress32
// Description: Returns the full address as a 32-bit integer
// ----------------------------------------------------------------
uint32 FNetAddress4::GetAddress32() const
{
	return ((uint32)m_aAddress[0] << 24) |
		((uint32)m_aAddress[1] << 16) |
		((uint32)m_aAddress[2] << 8) |
		((uint32)m_aAddress[3]);
}

// ----------------------------------------------------------------
// Function:	ToString
// Description: Returns the address as "x.y.z.w:port"
// ----------------------------------------------------------------
FString FNetAddress4::ToString() const
{
	return FStringFormat("%u.%u.%u.%u:%u",
		m_aAddress[0], m_aAddress[1], m_aAddress[2], m_aAddress[3], m_Port);
}

// ----------------------------------------------------------------
// Function:	IsAny
// Description: Returns true if this is the any address (0.0.0.0)
// ----------------------------------------------------------------
bool FNetAddress4::IsAny() const
{
	return m_aAddress[0] == 0 && m_aAddress[1] == 0 && m_aAddress[2] == 0 && m_aAddress[3] == 0;
}

// ----------------------------------------------------------------
// Function:	IsLoopback
// Description: Returns true if this is the loopback address
// ----------------------------------------------------------------
bool FNetAddress4::IsLoopback() const
{
	return m_aAddress[0] == 127 && m_aAddress[1] == 0 && m_aAddress[2] == 0 && m_aAddress[3] == 1;
}

// ----------------------------------------------------------------
// Function:	operator ==
// Description: N/A
// ----------------------------------------------------------------
bool FNetAddress4::operator == (const FNetAddress4& Other) const
{
	return m_aAddress[0] == Other.m_aAddress[0] &&
		m_aAddress[1] == Other.m_aAddress[1] &&
		m_aAddress[2] == Other.m_aAddress[2] &&
		m_aAddress[3] == Other.m_aAddress[3] &&
		m_Port == Other.m_Port;
}

// ----------------------------------------------------------------
// Function:	operator !=
// Description: N/A
// ----------------------------------------------------------------
bool FNetAddress4::operator != (const FNetAddress4& Other) const
{
	return !(*this == Other);
}

// ----------------------------------------------------------------
// Function:	Loopback
// Description: Returns 127.0.0.1 with specified port
// ----------------------------------------------------------------
FNetAddress4 FNetAddress4::Loopback(uint16 Port)
{
	return FNetAddress4(127, 0, 0, 1, Port);
}

// ----------------------------------------------------------------
// Function:	Any
// Description: Returns 0.0.0.0 with specified port
// ----------------------------------------------------------------
FNetAddress4 FNetAddress4::Any(uint16 Port)
{
	return FNetAddress4(0, 0, 0, 0, Port);
}
