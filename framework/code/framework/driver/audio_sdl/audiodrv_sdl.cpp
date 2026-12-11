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
	virtual FString GetInstalledApi() const override;
	virtual FArray<FAudioApiInfo> EnumerateApi() const override;

	float32* GetMixBuffer(int nSamples);

private:
	bool InitSubSystem(int PlatformApi);

private:
	FArray<float32, 32> m_MixBuffer;
	SDL_AudioStream* m_pStream = nullptr;
	bool m_bSubSystemInitialized = false;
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
		FAudioDriver_SDL* pAudioDrv = (FAudioDriver_SDL*)pUserData;

		const int nSamples = RequiredAmount >> 2;
		const int nFrames = nSamples / int(pAudioDrv->GetMixer().GetMixInfo().m_nChannels);

		float32* pMixBuffer = pAudioDrv->GetMixBuffer(nSamples);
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

	if (!InitSubSystem(InitInfo.m_PlatformApi))
		return false;

	// Set desired audio spec
	SDL_AudioSpec AudioSpec;
	if (!SDL_GetAudioDeviceFormat(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &AudioSpec, nullptr))
	{
		FLog::Error("[SDLAudioDrv] SDL_GetAudioDeviceFormat failed with error message '%s'", SDL_GetError());
		Uninstall();
		return false;
	}

	AudioSpec.format = SDL_AUDIO_F32;
	AudioSpec.channels = InitInfo.m_nChannels;

	if (InitInfo.m_SampleRate != F_AUDIO_DEFAULT_RATE)
		AudioSpec.freq = InitInfo.m_SampleRate;

	// Open device
	m_pStream = SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &AudioSpec, SDLAudioCallback, this);
	if (m_pStream == nullptr)
	{
		FLog::Error("[SDLAudioDrv] SDL_OpenAudioDeviceStream failed with error message '%s'", SDL_GetError());
		Uninstall();
		return false;
	}

	// Get obtained audio spec
	int BufferSizeFrames = -1;
	if (!SDL_GetAudioDeviceFormat(SDL_GetAudioStreamDevice(m_pStream), &AudioSpec, &BufferSizeFrames))
	{
		FLog::Error("[SDLAudioDrv] SDL_GetAudioDeviceFormat failed with error message '%s'", SDL_GetError());
		Uninstall();
		return false;
	}

	const int Latency = 1000LL * BufferSizeFrames / AudioSpec.freq;
	FLog::Info("[SDLAudioDrv] Installed successfully (API: %s, Sample Rate: %i Hz, Buffer Size: %i, Latency: %i ms)", SDL_GetCurrentAudioDriver(), AudioSpec.freq, BufferSizeFrames, Latency);

	// Initialize mixer
	m_Mixer.Initialize(AudioSpec.channels, AudioSpec.freq);

	// Preallocate mix buffer
	GetMixBuffer(BufferSizeFrames * AudioSpec.channels);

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

	if (m_bSubSystemInitialized)
	{
		SDL_QuitSubSystem(SDL_INIT_AUDIO);
		m_bSubSystemInitialized = false;
	}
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

// ----------------------------------------------------------------
// Function:	GetInstalledApi
// Description:	N/A
// ----------------------------------------------------------------
FString FAudioDriver_SDL::GetInstalledApi() const
{
	const char* pApiName = m_pStream != nullptr ? SDL_GetCurrentAudioDriver() : nullptr;
	return pApiName != nullptr ? pApiName : "";
}

// ----------------------------------------------------------------
// Function:	EnumerateApi
// Description:	N/A
// ----------------------------------------------------------------
FArray<FAudioApiInfo> FAudioDriver_SDL::EnumerateApi() const
{
	const int nDrivers = SDL_GetNumAudioDrivers();

	FArray<FAudioApiInfo> ApiList;
	ApiList.SetNum(nDrivers);

	for (int i = 0; i < nDrivers; i++)
		ApiList[i] = FAudioApiInfo{ SDL_GetAudioDriver(i), i };

	return ApiList;
}

// ----------------------------------------------------------------
// Function:	GetMixBuffer
// Description:	N/A
// ----------------------------------------------------------------
inline float32* FAudioDriver_SDL::GetMixBuffer(int nSamples)
{
	if (m_MixBuffer.GetNum() < nSamples)
		m_MixBuffer.SetNum(nSamples);

	return m_MixBuffer.GetPtr();
}

// ----------------------------------------------------------------
// Function:	InitSubSystem
// Description:	N/A
// ----------------------------------------------------------------
bool FAudioDriver_SDL::InitSubSystem(int PlatformApi)
{
	const char* pRequestedDriver = "";
	const char* pCurrentDriver = SDL_GetCurrentAudioDriver();

	// Handle explicit API selection
	if (PlatformApi != F_AUDIO_DEFAULT_API)
	{
		pRequestedDriver = SDL_GetAudioDriver(PlatformApi);
		if (pRequestedDriver == nullptr)
		{
			FLog::Error("[SDLAudioDrv] Invalid audio API index %i", PlatformApi);
			return false;
		}

		if (pCurrentDriver != nullptr && SDL_strcmp(pCurrentDriver, pRequestedDriver) != 0)
		{
			FLog::Error("[SDLAudioDrv] Cannot select API '%s' while SDL audio is using '%s'", pRequestedDriver, pCurrentDriver);
			return false;
		}
	}

	// An empty override selects automatic detection even with an environment setting
	if (pCurrentDriver == nullptr && !SDL_SetHintWithPriority(SDL_HINT_AUDIO_DRIVER, pRequestedDriver, SDL_HINT_OVERRIDE))
	{
		FLog::Error("[SDLAudioDrv] Failed to set audio driver hint: %s", SDL_GetError());
		return false;
	}

	// Initialize audio subsystem
	m_bSubSystemInitialized = SDL_InitSubSystem(SDL_INIT_AUDIO);
	if (!m_bSubSystemInitialized)
		FLog::Error("[SDLAudioDrv] SDL_InitSubSystem(SDL_INIT_AUDIO) failed with error message '%s'", SDL_GetError());

	if (pCurrentDriver == nullptr)
		SDL_ResetHint(SDL_HINT_AUDIO_DRIVER);

	return m_bSubSystemInitialized;
}
