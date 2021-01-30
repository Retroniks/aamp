// ----------------------------------------------------------------
// File: audiodrv_sdl.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <SDL2/SDL.h>
#include <framework/base/container/array.h>
#include <framework/base/system/system.h>
#include <framework/base/concurrency/mutex.h>
#include <framework/audio/base/audiodrv.h>
#include <framework/audio/base/mixer/mixer.h>

// ----------------------------------------------------------------
// Class:		FAudioDriver_SDL
// Description: N/A
// ----------------------------------------------------------------
class FAudioDriver_SDL : public FAudioDriver
{
	F_CLASS_DECLARE(FAudioDriver_SDL, FAudioDriver);

public:
	FAudioDriver_SDL();
	virtual ~FAudioDriver_SDL();

	virtual bool Install(const LInitInfo& InitInfo) override;
	virtual void Uninstall() override;
	virtual void Start() override;
	virtual void Stop() override;
	virtual bool IsStarted() override;
	virtual fp32 GetLoad() const override { return 0.0f; }
	virtual FArray<LApiInfo> EnumerateAPI() const override { return FArray<LApiInfo>(); }

private:
	SDL_AudioDeviceID m_hDevice;
};

F_CLASS_REGISTER_EX(FAudioDriver_SDL, "SDLAudioDrv");

// ----------------------------------------------------------------
// Function:	SDLAudioCallback
// Description: Heart
// ----------------------------------------------------------------
static void SDLAudioCallback(void* pUserData, uint8* pOutputBuffer, int nBytes)
{
	const int nFrames = nBytes >> 3;

	FAudioDriver_SDL* pAudioDrv = (FAudioDriver_SDL*)pUserData;
	pAudioDrv->GetMixer().Mix((fp32*)pOutputBuffer, nFrames, true);
}

// ----------------------------------------------------------------
// Function:	FAudioDriver
// Description: N/A
// ----------------------------------------------------------------
FAudioDriver_SDL::FAudioDriver_SDL() : m_hDevice(0)
{
}

// ----------------------------------------------------------------
// Function:	~FAudioDriver
// Description: N/A
// ----------------------------------------------------------------
FAudioDriver_SDL::~FAudioDriver_SDL()
{
	Uninstall();
}

// ----------------------------------------------------------------
// Function:	Install
// Description: N/A
// ----------------------------------------------------------------
bool FAudioDriver_SDL::Install(const LInitInfo& InitInfo)
{
	F_ASSERT(InitInfo.nChannels == 2);

	// Init SDL audio subsystem
	SDL_Init(SDL_INIT_AUDIO);

	// Setup audio format
	SDL_AudioSpec AudioSpecDesired;
	SDL_AudioSpec AudioSpecObtained;
	FMemory::Zero(AudioSpecDesired);
	FMemory::Zero(AudioSpecObtained);

	AudioSpecDesired.freq = 0;
	AudioSpecDesired.format = AUDIO_F32;
	AudioSpecDesired.callback = SDLAudioCallback;
	AudioSpecDesired.channels = InitInfo.nChannels;
	AudioSpecDesired.samples = 0;
	AudioSpecDesired.userdata = this;

	// Open default device
	m_hDevice = SDL_OpenAudioDevice(nullptr, false, &AudioSpecDesired, &AudioSpecObtained, SDL_AUDIO_ALLOW_FREQUENCY_CHANGE);
	if (m_hDevice == 0)
	{
		FLog::Error("[SDLAudioDrv] SDL_OpenAudioDevice failed with error message '%s'", SDL_GetError());
		return false;
	}

	FLog::Info("[SDLAudioDrv] Installed successfully (Sample Rate: %i Hz, Buffer Size: %i)", AudioSpecObtained.freq, AudioSpecObtained.samples);

	// Initialize mixer
	m_Mixer.Initialize(AudioSpecDesired.channels, AudioSpecObtained.freq);

	return true;
}

// ----------------------------------------------------------------
// Function:	Uninstall
// Description: N/A
// ----------------------------------------------------------------
void FAudioDriver_SDL::Uninstall()
{
	SDL_PauseAudioDevice(m_hDevice, true);
	SDL_CloseAudioDevice(m_hDevice);

	m_hDevice = 0;
}

// ----------------------------------------------------------------
// Function:	Start
// Description: N/A
// ----------------------------------------------------------------
void FAudioDriver_SDL::Start()
{
	SDL_PauseAudioDevice(m_hDevice, false);
}

// ----------------------------------------------------------------
// Function:	Stop
// Description: N/A
// ----------------------------------------------------------------
void FAudioDriver_SDL::Stop()
{
	SDL_PauseAudioDevice(m_hDevice, true);
}

// ----------------------------------------------------------------
// Function:	IsStarted
// Description: N/A
// ----------------------------------------------------------------
bool FAudioDriver_SDL::IsStarted()
{
	return SDL_GetAudioDeviceStatus(m_hDevice) == SDL_AUDIO_PLAYING;
}

// ----------------------------------------------------------------
// Class:		GetDeviceInfo
// Description: N/A
// ----------------------------------------------------------------
FAudioDriver::LPlatformInfo FAudioDriver_SDL::GetPlatformInfo() const
{
	return FAudioDriver::LPlatformInfo();
}
