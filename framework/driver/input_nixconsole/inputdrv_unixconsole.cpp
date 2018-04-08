// ----------------------------------------------------------------
// File: inputdrv_unixconsole.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <stdio.h>
#include <signal.h>
#include <termios.h>
#include <sys/select.h>
#include <framework/input/inputdrv.h>

// http://jakash3.wordpress.com/2011/12/23/conio-h-for-linux/
static void terminal_lnbuf(int yn) {
	struct termios oldt, newt;
	tcgetattr(0, &oldt);
	newt = oldt;
	if (!yn) newt.c_lflag &= ~ICANON;
	else newt.c_lflag |= ICANON;
	tcsetattr(0, TCSANOW, &newt);
}

static void terminal_echo(int yn) {
	struct termios oldt, newt;
	tcgetattr(0, &oldt);
	newt = oldt;
	if (!yn) newt.c_lflag &= ~ECHO;
	else newt.c_lflag |= ECHO;
	tcsetattr(0, TCSANOW, &newt);
}

static int getch() {
	int ch;
	terminal_lnbuf(0);
	terminal_echo(0);
	ch = getchar();
	terminal_lnbuf(1);
	terminal_echo(1);
	return ch;
}

static int kbhit_block_timeout(int ms)
{
	// block signals
	sigset_t sigset, oldset;
    sigemptyset(&sigset);
    sigaddset(&sigset, SIGHUP);
    sigaddset(&sigset, SIGINT);
    sigaddset(&sigset, SIGTERM);
    sigprocmask(SIG_BLOCK, &sigset, &oldset);

	int ret;
	fd_set fds;
	terminal_lnbuf(0);
	terminal_echo(0);
	struct timespec tv;
	tv.tv_sec = 0;
	tv.tv_nsec = ms * 1000000L;
	FD_ZERO(&fds);
	FD_SET(0, &fds);
	pselect(1, &fds, 0, 0, &tv, &oldset);
	ret = FD_ISSET(0, &fds);
	terminal_lnbuf(1);
	terminal_echo(1);

	return ret;
}

// ----------------------------------------------------------------
// Class:		FInputDriver_NixConsole
// Description: N/A
// ----------------------------------------------------------------
class FInputDriver_NixConsole : public FInputDriver
{
	F_CLASS_DECLARE(FInputDriver_NixConsole, FInputDriver);

public:
	~FInputDriver_NixConsole() { Uninstall(); }

	virtual bool Install(bool bSupportGameController) override { return true; }
	virtual void Uninstall() override { }

	virtual void StartTextInput() override { }
	virtual void StopTextInput() override { }

	virtual void OnSystemUpdate(const FStepInfo&) override;
};

F_CLASS_REGISTER_EX(FInputDriver_NixConsole, "ConsoleInputDrv");

// ----------------------------------------------------------------
// Function:	OnSystemUpdate
// Description: N/A
// ----------------------------------------------------------------
void FInputDriver_NixConsole::OnSystemUpdate(const FStepInfo& StepInfo)
{
	m_State->ClearEvents();
	m_State->Tick(StepInfo);

	if (kbhit_block_timeout(250))
	{
		const int Key = getch();
		if (FStringTools::IsGraph(Key))
		{
			FInputEvent Event;
			Event.ConstructTextEvent(0, F_INPUT_INVALID_WINDOW, (char)Key);
			m_State->AddEvent(Event);
		}
	}
}
