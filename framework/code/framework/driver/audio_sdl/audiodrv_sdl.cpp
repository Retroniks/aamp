// ----------------------------------------------------------------
// File: audiodrv_sdl.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <SDL3/SDL.h>
#include <framework/base/container/array.h>
#include <framework/base/system/system.h>
#include <framework/base/concurrency/mutex.h>
#include <framework/audio/base/audiodrv.h>
#include <framework/audio/base/mixer/mixer.h>

// ----------------------------------------------------------------
// Class:		FAudioDriver_SDL
// Description:	N/A
// ----------------------------------------------------------------
class FAudioDriver_SDL : public FAudioDriver
{
	F_CLASS_DECLARE(FAudioDriver_SDL, FAudioDriver);

public:
	FAudioDriver_SDL();
	virtual ~FAudioDriver_SDL();

	virtual bool Install(const FAudioInitInfo& InitInfo) override;
	virtual void Uninstall() override;
	virtual void Start() override;
	virtual void Stop() override;
	virtual bool IsStarted() override;
	virtual float32 GetLoad() const override { return 0.0f; }
	virtual FArray<FAudioApiInfo> EnumerateAPI() const override { return FArray<FAudioApiInfo>(); }

private:
	SDL_AudioStream* m_pStream = nullptr;
};

F_CLASS_REGISTER_EX(FAudioDriver_SDL, "SDLAudioDrv");

// ----------------------------------------------------------------
// Function:	SDLAudioCallback
// Description:	Heart
// ----------------------------------------------------------------
static void SDLAudioCallback(void* pUserData, SDL_AudioStream* pStream, int RequiredAmount, int /*TotalAmount*/)
{
	if (RequiredAmount > 0)
	{
		const int nFrames = RequiredAmount >> 3;
		float32* pMixBuffer = FAllocStackAligned(float32, RequiredAmount, 32);

		FAudioDriver_SDL* pAudioDrv = (FAudioDriver_SDL*)pUserData;
		pAudioDrv->GetMixer().Mix(pMixBuffer, nFrames, true);

		SDL_PutAudioStreamData(pStream, pMixBuffer, RequiredAmount);
	}
}

// ----------------------------------------------------------------
// Function:	FAudioDriver
// Description:	N/A
// ----------------------------------------------------------------
FAudioDriver_SDL::FAudioDriver_SDL()
{
}

// ----------------------------------------------------------------
// Function:	~FAudioDriver
// Description:	N/A
// ----------------------------------------------------------------
FAudioDriver_SDL::~FAudioDriver_SDL()
{
	Uninstall();
}

// ----------------------------------------------------------------
// Function:	Install
// Description:	N/A
// ----------------------------------------------------------------
bool FAudioDriver_SDL::Install(const FAudioInitInfo& InitInfo)
{
	if (InitInfo.m_nChannels != 2)
	{
		FLog::Error("[SDLAudioDrv] Only 2 channels (stereo) supported");
		return false;
	}

	// Init SDL audio subsystem
	if (SDL_InitSubSystem(SDL_INIT_AUDIO) == false)
	{
		FLog::Error("[SDLAudioDrv] SDL_InitSubSystem(SDL_INIT_AUDIO) failed with error message '%s'", SDL_GetError());
		return false;
	}

	// Set desired audio spec
	SDL_AudioSpec AudioSpec;
	SDL_GetAudioDeviceFormat(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &AudioSpec, nullptr);

	AudioSpec.format = SDL_AUDIO_F32;
	AudioSpec.channels = InitInfo.m_nChannels;

	if (InitInfo.m_SampleRate != F_AUDIO_DEFAULT_RATE)
		AudioSpec.freq = InitInfo.m_SampleRate;

	// Open device
	m_pStream = SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &AudioSpec, SDLAudioCallback, this );
	if (m_pStream == nullptr)
	{
		FLog::Error("[SDLAudioDrv] SDL_OpenAudioDevice failed with error message '%s'", SDL_GetError());
		return false;
	}

	// Get obtained audio spec
	int BufferSizeFrames = -1;
	SDL_GetAudioDeviceFormat(SDL_GetAudioStreamDevice(m_pStream), &AudioSpec, &BufferSizeFrames);

	const int Latency = 1000LL * BufferSizeFrames / AudioSpec.freq;
	FLog::Info("[SDLAudioDrv] Installed successfully (API: %s, Sample Rate: %i Hz, Buffer Size: %i, Latency: %i ms)", SDL_GetCurrentAudioDriver(), AudioSpec.freq, BufferSizeFrames, Latency);

	// Initialize mixer
	m_Mixer.Initialize(AudioSpec.channels, AudioSpec.freq);

	return true;
}

// ----------------------------------------------------------------
// Function:	Uninstall
// Description:	N/A
// ----------------------------------------------------------------
void FAudioDriver_SDL::Uninstall()
{
	if (m_pStream)
	{
		SDL_PauseAudioStreamDevice(m_pStream);
		SDL_DestroyAudioStream(m_pStream);

		m_pStream = nullptr;
	}

	SDL_QuitSubSystem(SDL_INIT_AUDIO);
}

// ----------------------------------------------------------------
// Function:	Start
// Description:	N/A
// ----------------------------------------------------------------
void FAudioDriver_SDL::Start()
{
	if (!IsStarted())
	{
		m_Mixer.ResetSampleClock();

		SDL_ResumeAudioStreamDevice(m_pStream);
	}
}

// ----------------------------------------------------------------
// Function:	Stop
// Description:	N/A
// ----------------------------------------------------------------
void FAudioDriver_SDL::Stop()
{
	SDL_PauseAudioStreamDevice(m_pStream);
}

// ----------------------------------------------------------------
// Function:	IsStarted
// Description:	N/A
// ----------------------------------------------------------------
bool FAudioDriver_SDL::IsStarted()
{
	return SDL_AudioDevicePaused(SDL_GetAudioStreamDevice(m_pStream)) == false;
}
