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

	virtual bool Install(FAudioFormat Format, int SuggestedLatency) override;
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
FAudioDriver_SDL::FAudioDriver_SDL()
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
bool FAudioDriver_SDL::Install(FAudioFormat Format, int SuggestedLatency)
{
	F_ASSERT2(Format == FAudioFormat::STEREO, "Only stereo format are supported.");

	m_Format = Format;

	SDL_AudioSpec AudioSpecDesired;
	SDL_AudioSpec AudioSpecObtained;
	AudioSpecDesired.freq = 44100;
	AudioSpecDesired.format = AUDIO_F32;
	AudioSpecDesired.callback = SDLAudioCallback;
	AudioSpecDesired.channels = GetNumChannels();
	AudioSpecDesired.samples = 512;
	AudioSpecDesired.userdata = this;

	if (SDL_OpenAudio(&AudioSpecDesired, &AudioSpecObtained) < 0)
	{
		FLog::Print("[SDLAudioDrv] SDL_OpenAudio failed\n");
		return false;
	}

	// Initialize Mixer
	m_Mixer.Initialize(GetNumChannels(), AudioSpecObtained.freq);

	// Start stream
	Start();

	return true;
}

// ----------------------------------------------------------------
// Function:	Uninstall
// Description: N/A
// ----------------------------------------------------------------
void FAudioDriver_SDL::Uninstall()
{
	Stop();
	SDL_CloseAudio();
}

// ----------------------------------------------------------------
// Function:	Start
// Description: N/A
// ----------------------------------------------------------------
void FAudioDriver_SDL::Start()
{
	SDL_PauseAudio(false);
}

// ----------------------------------------------------------------
// Function:	Stop
// Description: N/A
// ----------------------------------------------------------------
void FAudioDriver_SDL::Stop()
{
	SDL_PauseAudio(true);
}

// ----------------------------------------------------------------
// Function:	IsStopped
// Description: N/A
// ----------------------------------------------------------------
bool FAudioDriver_SDL::IsStopped() const
{
	return SDL_GetAudioStatus() != SDL_AUDIO_PLAYING;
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
