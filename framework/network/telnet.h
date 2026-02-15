// ----------------------------------------------------------------
// File: telnet.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/container/array.h>
#include <framework/base/container/string.h>
#include <framework/base/types/sharedptr.h>
#include <framework/network/netdrv.h>

// ----------------------------------------------------------------
// Enum:		ETelnetIACState
// Description: Tracks IAC command sequence parsing across buffers
// ----------------------------------------------------------------
enum class ETelnetIACState
{
	NORMAL,				// Normal data
	GOT_IAC,			// Received IAC byte (255), waiting for command
	GOT_COMMAND,		// Received IAC + command (251-254), waiting for option
};

// ----------------------------------------------------------------
// Class:		FTelnetClient
// Description: Telnet client for outgoing connections
// ----------------------------------------------------------------
class FTelnetClient
{
public:
	FTelnetClient();
	~FTelnetClient();

	// Connect to a remote host
	bool Connect(const char* pHost, uint16 Port);
	// Connect to a remote address
	bool Connect(const FNetAddress4& Address);
	// Disconnect from the server
	void Disconnect();
	// Update the client - call this regularly to receive data
	void Update();

	// Send a line of text with CRLF termination
	bool SendLine(const FString& Line);
	// Send raw data
	bool Send(const void* pData, int Size);
	// Check if connected to a server
	bool IsConnected() const { return m_Socket.IsOpen() && m_Socket.GetState() == ENetSocketState::CONNECTED; }
	// Get the remote address
	bool GetRemoteAddress(FNetAddress4& rAddress) const { return m_Socket.GetRemoteAddress(rAddress); }
	// Get the underlying socket for advanced operations
	FNetSocketTCP* GetSocket() { return &m_Socket; }

	// Get available received data (after telnet protocol processing)
	int GetReceivedData(void* pBuffer, int BufferSize);
	// Check if there is received data available
	bool HasReceivedData() const { return m_ReceiveBuffer.IsNonEmpty(); }
	// Clear the receive buffer
	void ClearReceivedData() { m_ReceiveBuffer.Clear(); }

private:
	void ReceiveData();
	void ProcessTelnetData(const char* pData, int nBytes);

	FNetSocketTCP m_Socket;
	FString m_ReceiveBuffer;
	ETelnetIACState m_IACState;
};

// ----------------------------------------------------------------
// Class:		FTelnetServerClient
// Description: Represents a connected client on the server side
// ----------------------------------------------------------------
class FTelnetServerClient
{
public:
	FTelnetServerClient(FSharedPtr<FNetSocketTCP> Socket, const FNetAddress4& Address);
	~FTelnetServerClient();

	// Send a line of text with CRLF termination
	bool SendLine(const FString& Line);
	// Send raw data
	bool Send(const void* pData, int Size);
	// Receive available data (non-blocking). Returns number of bytes received, 0 on disconnect, -1 on error
	int Receive(void* pBuffer, int BufferSize);
	// Check if data is available to read
	bool HasDataAvailable() const;
	// Get the remote address of this client
	const FNetAddress4& GetRemoteAddress() const { return m_RemoteAddress; }
	// Check if the client is still connected
	bool IsConnected() const { return m_Socket != nullptr && m_Socket->IsOpen(); }
	// Disconnect the client
	void Disconnect();
	// Get the underlying socket for advanced operations
	FNetSocketTCP* GetSocket() const { return m_Socket.GetPtr(); }
	// Get/set the IAC parsing state (used by FTelnetServer for protocol processing)
	ETelnetIACState GetIACState() const { return m_IACState; }
	void SetIACState(ETelnetIACState State) { m_IACState = State; }

private:
	FSharedPtr<FNetSocketTCP> m_Socket;
	FNetAddress4 m_RemoteAddress;
	ETelnetIACState m_IACState;
};

// ----------------------------------------------------------------
// Class:		FTelnetServerListener
// Description: Callback interface for telnet server events
// ----------------------------------------------------------------
class FTelnetServerListener
{
public:
	virtual ~FTelnetServerListener() = default;

	// Called when a new client connects
	virtual void OnClientConnected(FTelnetServerClient* /*pClient*/) {}
	// Called when a client disconnects
	virtual void OnClientDisconnected(FTelnetServerClient* /*pClient*/) {}
	// Called when data is received from a client (after telnet protocol processing)
	virtual void OnClientData(FTelnetServerClient* /*pClient*/, const char* /*pData*/, int /*nBytes*/) {}
};

// ----------------------------------------------------------------
// Class:		FTelnetServer
// Description: Telnet server that can accept multiple clients
// ----------------------------------------------------------------
class FTelnetServer
{
public:
	FTelnetServer();
	~FTelnetServer();

	// Start listening on the specified port
	bool Start(uint16 Port);
	// Stop the server and disconnect all clients
	void Stop();
	// Update the server - call this regularly to accept connections and receive data
	void Update();

	// Set the event listener
	void SetListener(FTelnetServerListener* pListener) { m_pListener = pListener; }
	// Send a line to all connected clients
	void BroadcastLine(const FString& Line);
	// Send raw data to all connected clients
	void Broadcast(const void* pData, int Size);
	// Get the number of connected clients
	int GetClientCount() const { return m_Clients.GetNum(); }
	// Get a client by index
	FTelnetServerClient* GetClient(int Index) { return m_Clients[Index]; }
	// Disconnect a specific client
	void DisconnectClient(FTelnetServerClient* pClient);
	// Check if the server is running
	bool IsRunning() const { return m_ListenSocket.IsOpen(); }
	// Get the port the server is listening on
	uint16 GetPort() const { return m_Port; }

private:
	void AcceptClients();
	void ReceiveData();
	void ProcessTelnetData(FTelnetServerClient* pClient, const char* pData, int nBytes);
	void RemoveDisconnectedClients();

	FNetSocketTCP m_ListenSocket;
	FArray<FTelnetServerClient*> m_Clients;
	FTelnetServerListener* m_pListener;
	uint16 m_Port;
};
