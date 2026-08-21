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

// Passed through to the application instead of being filtered as a stray control code, so an application can frame its own control channel inside the data stream
inline constexpr char F_TELNET_APPLICATION_CONTROL = 0x01;

// A client that stops reading is dropped once this much of its output is left waiting
inline constexpr int F_TELNET_MAX_SEND_BACKLOG = 256 * 1024;
// Connections beyond this are refused, so the per client backlog is also a total bound
inline constexpr int F_TELNET_MAX_CLIENTS = 8;

// ----------------------------------------------------------------
// Struct:		FTelnetSendQueue
// Description:	Output waiting for a non blocking socket to accept it
// ----------------------------------------------------------------
struct FTelnetSendQueue
{
	// Queue output for sending
	void Append(const void* pData, int Size);
	// Send as much as the socket accepts, returns false only when the socket failed
	bool Flush(FNetSocketTCP& rSocket);
	// Drop everything queued
	void Reset();

	// Returns the number of bytes still waiting to be sent
	int GetPendingBytes() const { return m_Buffer.GetLength() - m_Offset; }

private:
	// Drop the already sent prefix once it outweighs what is left
	void Compact();

	FString m_Buffer;
	int m_Offset = 0;
};

// ----------------------------------------------------------------
// Enum:		ETelnetIACState
// Description:	Tracks IAC command sequence parsing across buffers
// ----------------------------------------------------------------
enum class ETelnetIACState
{
	NORMAL,				// Normal data
	GOT_IAC,			// Received IAC byte (255), waiting for command
	GOT_COMMAND,		// Received IAC + command (251-254), waiting for option
	IN_SUBNEGOTIATION,	// Inside IAC SB, discarding the payload until IAC SE
	SUBNEGOTIATION_IAC,	// Received IAC inside a subnegotiation, waiting for SE
};

// ----------------------------------------------------------------
// Class:		FTelnetClient
// Description:	Telnet client for outgoing connections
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
	// Send as much queued output as the socket accepts, returns false when the connection is unusable
	bool Flush();
	// Drop every trace of the previous connection, so nothing carries over into the next one
	void ResetConnectionState();

	FNetSocketTCP m_Socket;
	FString m_ReceiveBuffer;
	FTelnetSendQueue m_SendQueue;
	ETelnetIACState m_IACState;
};

// ----------------------------------------------------------------
// Class:		FTelnetServerClient
// Description:	Represents a connected client on the server side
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
	// Send as much queued output as the socket accepts, returns false when the client must be dropped
	bool Flush();
	// Returns the number of bytes still waiting to be sent
	int GetPendingBytes() const { return m_SendQueue.GetPendingBytes(); }
	// Get/set the IAC parsing state (used by FTelnetServer for protocol processing)
	ETelnetIACState GetIACState() const { return m_IACState; }
	void SetIACState(ETelnetIACState State) { m_IACState = State; }

private:
	// Returns true when this many more bytes fit within the backlog limit
	bool CanQueue(int Size) const;

	FSharedPtr<FNetSocketTCP> m_Socket;
	FNetAddress4 m_RemoteAddress;
	FTelnetSendQueue m_SendQueue;
	// Set when output had to be refused, the client is dropped on the next flush pass
	bool m_bOutputOverflow = false;
	ETelnetIACState m_IACState;
};

// ----------------------------------------------------------------
// Class:		FTelnetServerListener
// Description:	Callback interface for telnet server events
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
// Description:	Telnet server that can accept multiple clients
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
	void FlushClients();
	void RemoveDisconnectedClients();

	FNetSocketTCP m_ListenSocket;
	FArray<FTelnetServerClient*> m_Clients;
	FTelnetServerListener* m_pListener;
	uint16 m_Port;
};
