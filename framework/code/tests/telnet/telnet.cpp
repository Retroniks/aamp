// ----------------------------------------------------------------
// File: telnet.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <framework/consoleapp/consoleapplication.h>
#include <framework/base/text/commandline.h>
#include <framework/base/container/string.h>
#include <framework/base/log/log.h>
#include <framework/base/time/stepinfo.h>
#include <framework/input/inputdrv.h>
#include <framework/network/netdrv.h>
#include <framework/network/telnet.h>

#ifdef F_WITH_NETDRV_SOCKET
	F_CLASS_LINK(FNetDriver);
#endif

// ----------------------------------------------------------------
// Command line definitions
// ----------------------------------------------------------------
enum
{
	TELNET_CMD_CONNECT,
	TELNET_CMD_LISTEN,
};

static constexpr FCommandLineSwitchDef TELNET_SWITCH_PORT = { 'p', "port", "Port number (default: 23)", FCommandLineSwitchDef::REQUIRE_VALUE };
static constexpr FCommandLineSwitchDef TELNET_SWITCH_HELP = { 'h', "help", "Show this help message", 0 };

static constexpr FCommandLineCommandDef COMMAND_DEFS[] =
{
	{ "connect",	"Connect to a remote host" },
	{ "listen",		"Listen for incoming connections" },
};

// ----------------------------------------------------------------
// Class:		FTelnetApplication
// Description:	Telnet client and server application
// ----------------------------------------------------------------
class FTelnetApplication : public FConsoleApplication, public FTelnetServerListener
{
	F_CLASS_DECLARE(FTelnetApplication, FConsoleApplication);

public:
	FTelnetApplication() = default;
	virtual ~FTelnetApplication() { Shutdown(); }

	virtual int Initialize(int nArgs, const char** ppArgs) override;
	virtual void OnInputEvent(const FInputState& InputState, const FInputEvent& Event) override;
	virtual void OnSystemUpdate(const FStepInfo& StepInfo) override;

	// FTelnetServerListener interface
	virtual void OnClientConnected(FTelnetServerClient* pClient) override;
	virtual void OnClientDisconnected(FTelnetServerClient* pClient) override;
	virtual void OnClientData(FTelnetServerClient* pClient, const char* pData, int nBytes) override;

private:
	bool StartClient(const char* pHost, uint16 Port);
	bool StartServer(uint16 Port);
	void Shutdown();

	void SendLine(const FString& Line);
	void ReceiveData();
	void DisplayReceivedData();

	FTelnetClient m_Client;
	FTelnetServer m_Server;
	FString m_InputBuffer;
	bool m_bServer = false;
};

// ----------------------------------------------------------------
// Function:	Initialize
// Description:	Parse command line and start client or server
// ----------------------------------------------------------------
int FTelnetApplication::Initialize(int nArgs, const char** ppArgs)
{
	FCommandLine CmdLine;
	CmdLine.RegisterSwitch(TELNET_SWITCH_PORT);
	CmdLine.RegisterSwitch(TELNET_SWITCH_HELP);

	if (!CmdLine.Parse(nArgs, ppArgs, COMMAND_DEFS))
		return 1;

	if (CmdLine.HasSwitch(TELNET_SWITCH_HELP) || CmdLine.GetNumCommands() == 0)
	{
		FLog::Print("Telnet client and server\n\n");
		CmdLine.PrintHelp();
		FLog::Print("\nExamples:\n");
		FLog::Print("  telnet connect example.com -p=80\n");
		FLog::Print("  telnet listen -p=8023\n");
		return 1;
	}

	int32 Port = 23;
	if (!CmdLine.ParseSwitchValue(TELNET_SWITCH_PORT, Port, 1, 65535))
		return 1;

	const uint16 nPort = uint16(Port);

	const int ParentResult = FConsoleApplication::Initialize(nArgs, ppArgs);
	if (ParentResult != 0)
		return ParentResult;

	SetColoredText(true);
	ClearScreen();

	FArray<FStaticString> Arguments;
	const int iCommand = CmdLine.GetCommand(0, Arguments);

	if (iCommand == TELNET_CMD_CONNECT)
	{
		if (Arguments.GetNum() < 1)
		{
			FLog::Error("Usage: telnet connect <host> [-p=port]");
			return 1;
		}

		SetCursorColor(FAnsiColor::CYAN);
		FLog::Print("========================================\n");
		FLog::Print("  Telnet Client\n");
		FLog::Print("========================================\n\n");
		SetCursorColor(FAnsiColor::WHITE);

		FLog::Print("Connecting to %s:%u...\n", Arguments[0].GetPtr(), nPort);

		if (!StartClient(Arguments[0].GetPtr(), nPort))
			return 1;

		SetCursorColor(FAnsiColor::GREEN);
		FLog::Print("Connected!\n\n");
		SetCursorColor(FAnsiColor::WHITE);
		FLog::Print("Type your message and press Enter to send. Press Ctrl+C to quit.\n\n");
	}
	else if (iCommand == TELNET_CMD_LISTEN)
	{
		SetCursorColor(FAnsiColor::CYAN);
		FLog::Print("========================================\n");
		FLog::Print("  Telnet Server\n");
		FLog::Print("========================================\n\n");
		SetCursorColor(FAnsiColor::WHITE);

		if (!StartServer(nPort))
			return 1;

		FLog::Print("Listening on port %u. Waiting for a connection...\n", nPort);
	}

	return 0;
}

// ----------------------------------------------------------------
// Function:	OnSystemUpdate
// Description:	Update loop - accept clients and receive data
// ----------------------------------------------------------------
void FTelnetApplication::OnSystemUpdate(const FStepInfo& StepInfo)
{
	FConsoleApplication::OnSystemUpdate(StepInfo);

	if (m_bServer)
		m_Server.Update();
	else
		m_Client.Update();

	ReceiveData();
}

// ----------------------------------------------------------------
// Function:	StartClient
// Description:	Open a TCP connection to a remote host
// ----------------------------------------------------------------
bool FTelnetApplication::StartClient(const char* pHost, uint16 Port)
{
	if (!m_Client.Connect(pHost, Port))
	{
		SetCursorColor(FAnsiColor::RED);
		FLog::Error("Failed to connect to %s:%u", pHost, Port);
		SetCursorColor(FAnsiColor::WHITE);
		return false;
	}

	return true;
}

// ----------------------------------------------------------------
// Function:	StartServer
// Description:	Bind and listen for incoming connections
// ----------------------------------------------------------------
bool FTelnetApplication::StartServer(uint16 Port)
{
	m_Server.SetListener(this);

	if (!m_Server.Start(Port))
		return false;

	m_bServer = true;
	return true;
}

// ----------------------------------------------------------------
// Function:	Shutdown
// Description:	Close all connections
// ----------------------------------------------------------------
void FTelnetApplication::Shutdown()
{
	m_Client.Disconnect();
	m_Server.Stop();
}

// ----------------------------------------------------------------
// Function:	OnClientConnected
// Description:	Server callback when a client connects
// ----------------------------------------------------------------
void FTelnetApplication::OnClientConnected(FTelnetServerClient* pClient)
{
	SetCursorColor(FAnsiColor::GREEN);
	FLog::Print("Client connected from %s\n\n", pClient->GetRemoteAddress().ToString().GetPtr());
	SetCursorColor(FAnsiColor::WHITE);
	FLog::Print("Type your message and press Enter to send. Press Ctrl+C to quit.\n\n");
}

// ----------------------------------------------------------------
// Function:	OnClientDisconnected
// Description:	Server callback when a client disconnects
// ----------------------------------------------------------------
void FTelnetApplication::OnClientDisconnected(FTelnetServerClient* pClient)
{
	SetCursorColor(FAnsiColor::YELLOW);
	FLog::Print("\nClient '%s' disconnected.\n", pClient->GetRemoteAddress().ToString().GetPtr());
	FLog::Print("Waiting for a new connection...\n");
	SetCursorColor(FAnsiColor::WHITE);
}

// ----------------------------------------------------------------
// Function:	OnClientData
// Description:	Server callback when data is received from a client
// ----------------------------------------------------------------
void FTelnetApplication::OnClientData(FTelnetServerClient* /*pClient*/, const char* pData, int nBytes)
{
	// Display the received data
	for (int i = 0; i < nBytes; i++)
		FLog::Print("%c", pData[i]);
}

// ----------------------------------------------------------------
// Function:	SendLine
// Description:	Send a line of text with CRLF termination
// ----------------------------------------------------------------
void FTelnetApplication::SendLine(const FString& Line)
{
	if (m_bServer)
	{
		// Send to all connected clients
		m_Server.BroadcastLine(Line);
	}
	else
	{
		// Send to server as client
		if (!m_Client.SendLine(Line))
		{
			SetCursorColor(FAnsiColor::RED);
			FLog::Error("Failed to send data");
			SetCursorColor(FAnsiColor::WHITE);
		}
	}
}

// ----------------------------------------------------------------
// Function:	ReceiveData
// Description:	Check for and receive incoming data (for client mode)
// ----------------------------------------------------------------
void FTelnetApplication::ReceiveData()
{
	// Server mode handles data in callbacks
	if (m_bServer)
		return;

	// Client mode - display received data
	DisplayReceivedData();
}

// ----------------------------------------------------------------
// Function:	DisplayReceivedData
// Description:	Display data received by the client
// ----------------------------------------------------------------
void FTelnetApplication::DisplayReceivedData()
{
	if (!m_Client.HasReceivedData())
		return;

	char aBuffer[4096];
	const int nReceived = m_Client.GetReceivedData(aBuffer, sizeof(aBuffer) - 1);

	if (nReceived > 0)
	{
		aBuffer[nReceived] = '\0';
		FLog::Print("%s", aBuffer);
	}

	// Check if still connected
	if (!m_Client.IsConnected())
	{
		SetCursorColor(FAnsiColor::YELLOW);
		FLog::Print("\nConnection closed by remote host.\n");
		SetCursorColor(FAnsiColor::WHITE);
		Shutdown();
	}
}

// ----------------------------------------------------------------
// Function:	OnInputEvent
// Description:	Handle keyboard input
// ----------------------------------------------------------------
void FTelnetApplication::OnInputEvent(const FInputState& /*InputState*/, const FInputEvent& Event)
{
	if (Event.IsTextEvent())
	{
		const FInputEventText& TextEvent = Event.GetTextEvent();
		m_InputBuffer += TextEvent.GetText();
		FLog::Print("%s", TextEvent.GetText().GetPtr());
		return;
	}

	if (Event.IsScanCodeEvent())
	{
		const FInputEventScanCode& ScanEvent = Event.GetScanCodeEvent();
		const FInputScanCode ScanCode = ScanEvent.GetScanCode();

		if (!ScanEvent.IsPress())
			return;

		if (ScanCode == F_INPUT_KEY_RETURN)
		{
			SendLine(m_InputBuffer);
			m_InputBuffer.Clear();
			FLog::Print("\n");
			return;
		}

		if (ScanCode == F_INPUT_KEY_BACKSPACE)
		{
			if (m_InputBuffer.IsNonEmpty())
			{
				m_InputBuffer.PopBack();
				FLog::Print("\b \b");
			}
			return;
		}
	}
}

// ----------------------------------------------------------------
// Function:	FMain
// Description:	Application entry point
// ----------------------------------------------------------------
int FMain(int nArgs, const char** ppArgs)
{
	const FSharedPtr<FNetDriver> NetDriver = FClassFactory::Create("NetDrv");
	if (NetDriver == nullptr)
	{
		FLog::Error("Failed to create NetDrv");
		return 1;
	}

	FSharedPtr<FTelnetApplication> App = FClassFactory::Create<FTelnetApplication>();
	return App->Main(nArgs, ppArgs);
}
