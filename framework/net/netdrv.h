// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: netdrv.h
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#pragma once

#include <framework/base/smartptr.h>
#include <framework/base/devicedriver.h>

class FString;

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FNetAddress4
// Description: IPv4 address
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FNetAddress4
{
public:
	// Construct 0.0.0.0:0
	FNetAddress4();
	// Construct 0.0.0.0:port
	FNetAddress4(uint16 Port);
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
	uint8 GetAddressByte(int i) const { F_ASSERT((uint)i < 4); return m_Address[i]; }

private:
	uint8 m_Address[4];
	uint16 m_Port;
};

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FNetSocketUDP
// Description: UDP socket
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FNetSocketUDP
{
public:
	FNetSocketUDP();
	~FNetSocketUDP();

	// Open socket
	bool Open(bool bBlocking = true);
	// Close socket
	bool Close();

private:
	puint m_hSocket;
};

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FNetSocketTCP
// Description: TCP socket
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FNetSocketTCP
{
public:
	FNetSocketTCP();
	~FNetSocketTCP();

	// Open socket
	bool Open(bool bBlocking = true);
	// Close socket
	bool Close();
	// Bind to address
	bool Bind(const FNetAddress4&);
	// Connect to the specified address
	bool Connect(const FNetAddress4&);
	// Wait for incomming connections
	bool Listen();
	// Accept incomming connection
	FSharedPtr<FNetSocketTCP> Accept();

private:
	int m_hSocket;
};

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Class:		FNetDriver
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
class FNetDriver : public FDeviceDriver
{
	F_CLASS_DECLARE(FNetDriver, FDeviceDriver);

public:
	FNetDriver();
	~FNetDriver();

	// Always responding
	bool IsResponding() const { return true; }
};
