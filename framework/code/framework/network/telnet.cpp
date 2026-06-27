// ----------------------------------------------------------------
// File: telnet.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <framework/network/telnet.h>
#include <framework/base/log/log.h>
#include <framework/base/memory/memory.h>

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
	m_ReceiveBuffer.Clear();
	m_IACState = ETelnetIACState::NORMAL;
	return true;
}

void FTelnetClient::Disconnect()
{
	m_Socket.Close();
	m_ReceiveBuffer.Clear();
	m_IACState = ETelnetIACState::NORMAL;
}

void FTelnetClient::Update()
{
	if (!IsConnected())
		return;

	ReceiveData();
}

bool FTelnetClient::SendLine(const FString& Line)
{
	if (!IsConnected())
		return false;

	// Build line with CRLF and send as a single operation
	FString Data = Line;
	Data += "\r\n";
	return m_Socket.SendAll(Data.GetPtr(), Data.GetLength());
}

bool FTelnetClient::Send(const void* pData, int Size)
{
	if (!IsConnected() || Size <= 0)
		return false;

	return m_Socket.SendAll(pData, Size);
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

	while (m_Socket.HasDataAvailable())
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
		else
		{
			// Error
			FLog::Error("Error receiving data");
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
			else
				m_IACState = ETelnetIACState::NORMAL;		// Other command - sequence complete
			break;

		case ETelnetIACState::GOT_COMMAND:
			// This byte is the option after WILL/WONT/DO/DONT - skip it
			m_IACState = ETelnetIACState::NORMAL;
			break;

		default:
			if (c == 255)
			{
				m_IACState = ETelnetIACState::GOT_IAC;
			}
			else if (c >= 32 || c == '\n' || c == '\r' || c == '\t')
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

bool FTelnetServerClient::SendLine(const FString& Line)
{
	if (!IsConnected())
		return false;

	// Build line with CRLF and send as a single operation
	FString Data = Line;
	Data += "\r\n";
	return m_Socket->SendAll(Data.GetPtr(), Data.GetLength());
}

bool FTelnetServerClient::Send(const void* pData, int Size)
{
	if (!IsConnected() || Size <= 0)
		return false;

	return m_Socket->SendAll(pData, Size);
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

		while (pClient->HasDataAvailable())
		{
			const int nReceived = pClient->Receive(aBuffer, sizeof(aBuffer) - 1);

			if (nReceived > 0)
			{
				aBuffer[nReceived] = '\0';
				ProcessTelnetData(pClient, aBuffer, nReceived);
			}
			else
			{
				// Disconnected or error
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
			else
				IACState = ETelnetIACState::NORMAL;			// Other command - sequence complete
			break;

		case ETelnetIACState::GOT_COMMAND:
			// This byte is the option after WILL/WONT/DO/DONT - skip it
			IACState = ETelnetIACState::NORMAL;
			break;

		default:
			if (c == 255)
			{
				IACState = ETelnetIACState::GOT_IAC;
			}
			else if (c >= 32 || c == '\n' || c == '\r' || c == '\t')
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
