// ----------------------------------------------------------------
// File: telnet.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <framework/network/telnet.h>
#include <framework/base/log/log.h>
#include <framework/base/memory/memory.h>

// ----------------------------------------------------------------
// FTelnetSendQueue Implementation
// ----------------------------------------------------------------

// ----------------------------------------------------------------
// Function:	Append
// Description:	Queue output for sending
// ----------------------------------------------------------------
void FTelnetSendQueue::Append(const void* pData, int Size)
{
	F_ASSERT(pData != nullptr);
	F_ASSERT(Size > 0);

	m_Buffer += FString((const char*)pData, Size);
}

// ----------------------------------------------------------------
// Function:	Flush
// Description:	Send as much of the queue as the socket accepts
// ----------------------------------------------------------------
bool FTelnetSendQueue::Flush(FNetSocketTCP& rSocket)
{
	while (m_Offset < m_Buffer.GetLength())
	{
		const int Sent = rSocket.Send(m_Buffer.GetPtr() + m_Offset, m_Buffer.GetLength() - m_Offset);
		if (Sent > 0)
		{
			m_Offset += Sent;
			continue;
		}

		// A full socket buffer is not an error, the remainder stays queued for a later flush
		if (Sent < 0 && rSocket.GetLastErrorWouldBlock())
		{
			Compact();
			return true;
		}

		return false;
	}

	// Output normally drains completely, which is the cheapest way to reclaim the buffer
	Reset();

	return true;
}

// ----------------------------------------------------------------
// Function:	Reset
// Description:	Drop everything queued
// ----------------------------------------------------------------
void FTelnetSendQueue::Reset()
{
	m_Buffer.Clear();
	m_Offset = 0;
}

// ----------------------------------------------------------------
// Function:	Compact
// Description:	Reclaim the already sent prefix of the buffer
// ----------------------------------------------------------------
void FTelnetSendQueue::Compact()
{
	// Without this the buffer keeps every byte ever queued while only the pending count shrinks, so a client that never fully drains grows it without limit
	if (m_Offset <= 0 || m_Offset < GetPendingBytes())
		return;

	m_Buffer = m_Buffer.GetSubstring(m_Offset);
	m_Offset = 0;
}

// ----------------------------------------------------------------
// FTelnetClient Implementation
// ----------------------------------------------------------------

FTelnetClient::FTelnetClient()
	: m_IACState(ETelnetIACState::NORMAL)
{
}

FTelnetClient::~FTelnetClient()
{
	Disconnect();
}

bool FTelnetClient::Connect(const char* pHost, uint16 Port)
{
	FNetAddress4 RemoteAddr(FString(pHost), Port);
	return Connect(RemoteAddr);
}

bool FTelnetClient::Connect(const FNetAddress4& Address)
{
	if (IsConnected())
	{
		FLog::Error("Telnet client is already connected");
		return false;
	}

	if (!m_Socket.Open(true))
	{
		FLog::Error("Failed to open socket");
		return false;
	}

	if (!m_Socket.Connect(Address))
	{
		FLog::Error("Failed to connect to %s", Address.ToString().GetPtr());
		m_Socket.Close();
		return false;
	}

	m_Socket.SetBlocking(false);
	ResetConnectionState();

	return true;
}

// ----------------------------------------------------------------
// Function:	ResetConnectionState
// Description:	Drop every trace of the previous connection
// ----------------------------------------------------------------
void FTelnetClient::ResetConnectionState()
{
	// Everything here belongs to one connection, so a reconnect must not inherit any of it, leaving the send queue behind would flush the previous session's input to the new endpoint
	m_ReceiveBuffer.Clear();
	m_SendQueue.Reset();
	m_IACState = ETelnetIACState::NORMAL;
}

void FTelnetClient::Disconnect()
{
	m_Socket.Close();
	ResetConnectionState();
}

void FTelnetClient::Update()
{
	if (!IsConnected())
		return;

	ReceiveData();
	Flush();
}

bool FTelnetClient::SendLine(const FString& Line)
{
	FString Data = Line;
	Data += "\r\n";

	return Send(Data.GetPtr(), Data.GetLength());
}

bool FTelnetClient::Send(const void* pData, int Size)
{
	if (!IsConnected() || Size <= 0)
		return false;

	// The socket is non-blocking, so output is queued and drained over later updates
	m_SendQueue.Append(pData, Size);

	return Flush();
}

bool FTelnetClient::Flush()
{
	if (!IsConnected())
		return false;

	// No backlog limit, a client only ever queues the short lines it types
	return m_SendQueue.Flush(m_Socket);
}

int FTelnetClient::GetReceivedData(void* pBuffer, int BufferSize)
{
	if (BufferSize <= 0 || m_ReceiveBuffer.IsEmpty())
		return 0;

	const int nCopySize = m_ReceiveBuffer.GetLength() < BufferSize ? m_ReceiveBuffer.GetLength() : BufferSize;
	FMemory::Copy(pBuffer, m_ReceiveBuffer.GetPtr(), nCopySize);

	// Remove copied data from buffer
	if (nCopySize >= m_ReceiveBuffer.GetLength())
		m_ReceiveBuffer.Clear();
	else
		m_ReceiveBuffer = m_ReceiveBuffer.GetSubstring(nCopySize);

	return nCopySize;
}

void FTelnetClient::ReceiveData()
{
	char aBuffer[4096];

	// A closed server reports no bytes available, so a read is the only way to see the end of the stream
	while (IsConnected())
	{
		const int nReceived = m_Socket.Receive(aBuffer, sizeof(aBuffer) - 1);

		if (nReceived > 0)
		{
			aBuffer[nReceived] = '\0';
			ProcessTelnetData(aBuffer, nReceived);
		}
		else if (nReceived == 0)
		{
			// Connection closed
			Disconnect();
			return;
		}
		else if (m_Socket.GetLastErrorWouldBlock())
		{
			// Nothing pending yet on a non-blocking socket
			return;
		}
		else
		{
			// The connection was reset
			Disconnect();
			return;
		}
	}
}

void FTelnetClient::ProcessTelnetData(const char* pData, int nBytes)
{
	for (int i = 0; i < nBytes; i++)
	{
		const unsigned char c = static_cast<unsigned char>(pData[i]);

		switch (m_IACState)
		{
		case ETelnetIACState::GOT_IAC:
			// This byte is the command after IAC
			if (c >= 251 && c <= 254)
				m_IACState = ETelnetIACState::GOT_COMMAND;	// WILL/WONT/DO/DONT - expect option byte
			else if (c == 250)
				m_IACState = ETelnetIACState::IN_SUBNEGOTIATION;	// SB - a payload follows, ended by IAC SE
			else
				m_IACState = ETelnetIACState::NORMAL;		// Other command - sequence complete
			break;

		case ETelnetIACState::GOT_COMMAND:
			// This byte is the option after WILL/WONT/DO/DONT - skip it
			m_IACState = ETelnetIACState::NORMAL;
			break;

		case ETelnetIACState::IN_SUBNEGOTIATION:
			// Subnegotiation payload carries option data, it is never user input
			if (c == 255)
				m_IACState = ETelnetIACState::SUBNEGOTIATION_IAC;
			break;

		case ETelnetIACState::SUBNEGOTIATION_IAC:
			// SE ends the subnegotiation, a repeated IAC is an escaped 255 inside the payload
			m_IACState = c == 240 ? ETelnetIACState::NORMAL : ETelnetIACState::IN_SUBNEGOTIATION;
			break;

		default:
			if (c == 255)
			{
				m_IACState = ETelnetIACState::GOT_IAC;
			}
			else if (c >= 32 || c == '\n' || c == '\r' || c == '\t' || c == F_TELNET_APPLICATION_CONTROL)
			{
				m_ReceiveBuffer += static_cast<char>(c);
			}
			break;
		}
	}
}

// ----------------------------------------------------------------
// FTelnetServerClient Implementation
// ----------------------------------------------------------------

FTelnetServerClient::FTelnetServerClient(FSharedPtr<FNetSocketTCP> Socket, const FNetAddress4& Address)
	: m_Socket(Socket)
	, m_RemoteAddress(Address)
	, m_IACState(ETelnetIACState::NORMAL)
{
	if (m_Socket)
		m_Socket->SetBlocking(false);
}

FTelnetServerClient::~FTelnetServerClient()
{
	Disconnect();
}

bool FTelnetServerClient::CanQueue(int Size) const
{
	return Size > 0 && !m_bOutputOverflow && Size <= F_TELNET_MAX_SEND_BACKLOG - GetPendingBytes();
}

bool FTelnetServerClient::SendLine(const FString& Line)
{
	// Checked before the CRLF copy is built, so an oversized line is not duplicated on the way in either
	if (!CanQueue(Line.GetLength() + 2))
	{
		m_bOutputOverflow = true;
		return false;
	}

	FString Data = Line;
	Data += "\r\n";

	return Send(Data.GetPtr(), Data.GetLength());
}

bool FTelnetServerClient::Send(const void* pData, int Size)
{
	if (!IsConnected() || Size <= 0)
		return false;

	// Refused before allocating, otherwise one oversized message is copied into every client's queue and only then are those clients dropped
	if (!CanQueue(Size))
	{
		m_bOutputOverflow = true;
		return false;
	}

	// The socket is non-blocking, so output is queued and drained over later updates
	m_SendQueue.Append(pData, Size);

	return Flush();
}

bool FTelnetServerClient::Flush()
{
	// Reporting failure leaves the removal to FlushClients, which still notifies the listener
	if (!IsConnected() || m_bOutputOverflow)
		return false;

	// Every append is gated, so the queue cannot exceed the backlog limit and needs no check here
	return m_SendQueue.Flush(*m_Socket);
}

int FTelnetServerClient::Receive(void* pBuffer, int BufferSize)
{
	if (!IsConnected())
		return -1;

	return m_Socket->Receive(pBuffer, BufferSize);
}

bool FTelnetServerClient::HasDataAvailable() const
{
	if (!IsConnected())
		return false;

	return m_Socket->HasDataAvailable();
}

void FTelnetServerClient::Disconnect()
{
	m_bOutputOverflow = false;
	m_SendQueue.Reset();

	if (m_Socket)
	{
		m_Socket->Close();
		m_Socket = nullptr;
	}
}

// ----------------------------------------------------------------
// FTelnetServer Implementation
// ----------------------------------------------------------------

FTelnetServer::FTelnetServer()
	: m_pListener(nullptr)
	, m_Port(0)
{
}

FTelnetServer::~FTelnetServer()
{
	Stop();
}

bool FTelnetServer::Start(uint16 Port)
{
	if (IsRunning())
	{
		FLog::Error("Telnet server is already running");
		return false;
	}

	if (!m_ListenSocket.Open(true))
	{
		FLog::Error("Failed to open telnet listen socket");
		return false;
	}

	m_ListenSocket.SetOption(ENetSocketOption::ReuseAddr, 1);

	FNetAddress4 BindAddr = FNetAddress4::Any(Port);

	if (!m_ListenSocket.Bind(BindAddr))
	{
		FLog::Error("Failed to bind telnet server to port %u", Port);
		m_ListenSocket.Close();
		return false;
	}

	if (!m_ListenSocket.Listen())
	{
		FLog::Error("Failed to listen on port %u", Port);
		m_ListenSocket.Close();
		return false;
	}

	m_ListenSocket.SetBlocking(false);
	m_Port = Port;

	return true;
}

void FTelnetServer::Stop()
{
	// Disconnect all clients
	for (int i = 0; i < m_Clients.GetNum(); i++)
		delete m_Clients[i];

	m_Clients.Clear();
	m_ListenSocket.Close();
	m_Port = 0;
}

void FTelnetServer::Update()
{
	if (!IsRunning())
		return;

	AcceptClients();
	ReceiveData();
	FlushClients();
	RemoveDisconnectedClients();
}

void FTelnetServer::AcceptClients()
{
	// Accept all pending connections
	while (true)
	{
		FNetAddress4 RemoteAddr;
		FSharedPtr<FNetSocketTCP> ClientSocket = m_ListenSocket.Accept(RemoteAddr);

		if (ClientSocket == nullptr)
			break;

		// Without a limit the per client send backlog is no bound at all, since the number of clients is whatever a peer chooses to open
		if (m_Clients.GetNum() >= F_TELNET_MAX_CLIENTS)
		{
			FLog::Warning("Refusing telnet client %s, already serving %i", RemoteAddr.ToString().GetPtr(), m_Clients.GetNum());
			ClientSocket->Close();
			continue;
		}

		FTelnetServerClient* pClient = new FTelnetServerClient(ClientSocket, RemoteAddr);
		m_Clients.PushBack(pClient);

		if (m_pListener)
			m_pListener->OnClientConnected(pClient);
	}
}

void FTelnetServer::ReceiveData()
{
	char aBuffer[4096];

	for (int i = 0; i < m_Clients.GetNum(); i++)
	{
		FTelnetServerClient* pClient = m_Clients[i];

		// A closed peer reports no bytes available, so a read is the only way to see the end of the stream
		while (pClient->IsConnected())
		{
			const int nReceived = pClient->Receive(aBuffer, sizeof(aBuffer) - 1);

			if (nReceived > 0)
			{
				aBuffer[nReceived] = '\0';
				ProcessTelnetData(pClient, aBuffer, nReceived);
			}
			else if (nReceived < 0 && pClient->GetSocket()->GetLastErrorWouldBlock())
			{
				// Nothing pending yet on a non-blocking socket
				break;
			}
			else
			{
				// Zero is a clean close, anything else means the connection was reset
				if (m_pListener)
					m_pListener->OnClientDisconnected(pClient);

				pClient->Disconnect();
				break;
			}
		}
	}
}

void FTelnetServer::ProcessTelnetData(FTelnetServerClient* pClient, const char* pData, int nBytes)
{
	FString ProcessedData;
	ProcessedData.Reserve(nBytes);

	ETelnetIACState IACState = pClient->GetIACState();

	for (int i = 0; i < nBytes; i++)
	{
		const unsigned char c = static_cast<unsigned char>(pData[i]);

		switch (IACState)
		{
		case ETelnetIACState::GOT_IAC:
			// This byte is the command after IAC
			if (c >= 251 && c <= 254)
				IACState = ETelnetIACState::GOT_COMMAND;	// WILL/WONT/DO/DONT - expect option byte
			else if (c == 250)
				IACState = ETelnetIACState::IN_SUBNEGOTIATION;	// SB - a payload follows, ended by IAC SE
			else
				IACState = ETelnetIACState::NORMAL;			// Other command - sequence complete
			break;

		case ETelnetIACState::GOT_COMMAND:
			// This byte is the option after WILL/WONT/DO/DONT - skip it
			IACState = ETelnetIACState::NORMAL;
			break;

		case ETelnetIACState::IN_SUBNEGOTIATION:
			// Subnegotiation payload carries option data, it is never user input
			if (c == 255)
				IACState = ETelnetIACState::SUBNEGOTIATION_IAC;
			break;

		case ETelnetIACState::SUBNEGOTIATION_IAC:
			// SE ends the subnegotiation, a repeated IAC is an escaped 255 inside the payload
			IACState = c == 240 ? ETelnetIACState::NORMAL : ETelnetIACState::IN_SUBNEGOTIATION;
			break;

		default:
			if (c == 255)
			{
				IACState = ETelnetIACState::GOT_IAC;
			}
			else if (c >= 32 || c == '\n' || c == '\r' || c == '\t' || c == F_TELNET_APPLICATION_CONTROL)
			{
				ProcessedData += static_cast<char>(c);
			}
			break;
		}
	}

	pClient->SetIACState(IACState);

	// Call the data callback with processed data
	if (m_pListener && ProcessedData.IsNonEmpty())
		m_pListener->OnClientData(pClient, ProcessedData.GetPtr(), ProcessedData.GetLength());
}

void FTelnetServer::FlushClients()
{
	for (int i = 0; i < m_Clients.GetNum(); i++)
	{
		FTelnetServerClient* pClient = m_Clients[i];
		if (!pClient->IsConnected() || pClient->Flush())
			continue;

		// Either the connection failed or the client stopped reading and its backlog grew past the limit
		FLog::Warning("Dropping telnet client %s with %i bytes of output queued",
			pClient->GetRemoteAddress().ToString().GetPtr(), pClient->GetPendingBytes());

		if (m_pListener)
			m_pListener->OnClientDisconnected(pClient);

		pClient->Disconnect();
	}
}

void FTelnetServer::RemoveDisconnectedClients()
{
	for (int i = m_Clients.GetNum() - 1; i >= 0; i--)
	{
		if (!m_Clients[i]->IsConnected())
		{
			delete m_Clients[i];
			m_Clients.RemoveAt(i);
		}
	}
}

void FTelnetServer::BroadcastLine(const FString& Line)
{
	for (int i = 0; i < m_Clients.GetNum(); i++)
		m_Clients[i]->SendLine(Line);
}

void FTelnetServer::Broadcast(const void* pData, int Size)
{
	for (int i = 0; i < m_Clients.GetNum(); i++)
		m_Clients[i]->Send(pData, Size);
}

void FTelnetServer::DisconnectClient(FTelnetServerClient* pClient)
{
	for (int i = 0; i < m_Clients.GetNum(); i++)
	{
		if (m_Clients[i] == pClient)
		{
			if (m_pListener)
				m_pListener->OnClientDisconnected(pClient);

			delete m_Clients[i];
			m_Clients.RemoveAt(i);

			break;
		}
	}
}
