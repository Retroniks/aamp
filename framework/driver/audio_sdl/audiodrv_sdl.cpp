// ----------------------------------------------------------------
// File: audiodrv_sdl.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <SDL2/SDL.h>
#include <framework/base/container/array.h>
#include <framework/base/system/system.h>
#include <framework/base/concurrency/mutex.h>
#include <framework/audio/mixer/mixerdsp.h>
#include <framework/audio/mixer/mixer.h>
#include <framework/audio/audiodrv.h>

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

	virtual bool Install(FAudioFormat Format) override;
	virtual void Uninstall() override;
	virtual void Start() override;
	virtual void Stop() override;
	virtual bool IsStopped() const override;
	virtual FMixer& GetMixer() override { return m_Mixer; }
	virtual FAudioDriverInfo GetInfo() const override;

	int GetNumChannels() const { return (int)m_Format; }
	int GetFramesFromTime(int ms) const { return m_Mixer.GetSampleRate() * ms / 1000; }
	int GetFramesFromTime(fp32 ms) const { return FMath::RoundInt(m_Mixer.GetSampleRate() * ms / 1000.0f); }

	void MixCallback(fp32* pOutput, int nFrames);

private:
	FMixer m_Mixer;
	FAudioFormat m_Format;
	SDL_AudioDeviceID m_hDevice;
};

F_CLASS_REGISTER_EX(FAudioDriver_SDL, "SDLAudioDrv");

// ----------------------------------------------------------------
// Function:	SDLAudioCallback
// Description: Heart
// ----------------------------------------------------------------
static void SDLAudioCallback(void* pUserData, uint8* pOutputBuffer, int nBytes)
{
	FAudioDriver_SDL* pAudioDrv = (FAudioDriver_SDL*)pUserData;
	pAudioDrv->MixCallback((fp32*)pOutputBuffer, nBytes / (4 * pAudioDrv->GetNumChannels()));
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
bool FAudioDriver_SDL::Install(FAudioFormat Format)
{
	F_ASSERT2(Format == FAudioFormat::STEREO, "Only stereo format are supported.");

	m_Format = Format;

	// Init SDL audio subsystem
	SDL_Init(SDL_INIT_AUDIO);

	// Setup audio format
	SDL_AudioSpec AudioSpecDesired;
	SDL_AudioSpec AudioSpecObtained;
	FMemory::Zero(AudioSpecDesired);
	FMemory::Zero(AudioSpecObtained);

	AudioSpecDesired.freq = 44100; // TODO: Should use device default
	AudioSpecDesired.format = AUDIO_F32;
	AudioSpecDesired.callback = SDLAudioCallback;
	AudioSpecDesired.channels = GetNumChannels();
	AudioSpecDesired.samples = 256;
	AudioSpecDesired.userdata = this;

	// Open default device
	m_hDevice = SDL_OpenAudioDevice(nullptr, false, &AudioSpecDesired, &AudioSpecObtained, SDL_AUDIO_ALLOW_FREQUENCY_CHANGE);
	if (m_hDevice == 0)
	{
		FLog::Error("[SDLAudioDrv] SDL_OpenAudioDevice failed with error message '%s'", SDL_GetError());
		return false;
	}
	
	// Initialize mixer
	m_Mixer.Initialize(GetNumChannels(), AudioSpecObtained.freq);

	return true;
}

// ----------------------------------------------------------------
// Function:	Uninstall
// Description: N/A
// ----------------------------------------------------------------
void FAudioDriver_SDL::Uninstall()
{
	Stop();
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
// Function:	IsStopped
// Description: N/A
// ----------------------------------------------------------------
bool FAudioDriver_SDL::IsStopped() const
{
	return SDL_GetAudioDeviceStatus(m_hDevice) != SDL_AUDIO_PLAYING;
}

// ----------------------------------------------------------------
// Function:	MixCallback
// Description: N/A
// ----------------------------------------------------------------
void FAudioDriver_SDL::MixCallback(fp32* pOutput, int nFrames)
{
	m_Mixer.Mix(pOutput, nFrames);
}

// ----------------------------------------------------------------
// Function:	GetInfo
// Description: N/A
// ----------------------------------------------------------------
FAudioDriverInfo FAudioDriver_SDL::GetInfo() const
{
	FAudioDriverInfo Info;
	Info.m_Format = m_Format;
	Info.m_SampleRate = m_Mixer.GetSampleRate();
	return Info;
}
