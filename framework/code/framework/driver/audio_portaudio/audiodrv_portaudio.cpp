// ----------------------------------------------------------------
// File: audiodrv_portaudio.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <portaudio.h>
#include <framework/base/memory/memory.h>
#include <framework/base/container/array.h>
#include <framework/base/concurrency/mutex.h>
#include <framework/audio/base/audiodrv.h>
#include <framework/audio/base/mixer/mixer.h>

#if defined F_PLATFORM_WINDOWS
#	include <sdk/portaudio/include/pa_win_wasapi.h>
#elif defined F_PLATFORM_LINUX
#	include <pa_linux_alsa.h>
#endif

static constexpr int PORTAUDIO_EXCLUSIVE_BIT = F_BIT(16);

// ----------------------------------------------------------------
// Class:		FAudioDriver_PortAudio
// Description:	N/A
// ----------------------------------------------------------------
class FAudioDriver_PortAudio : public FAudioDriver
{
	F_CLASS_DECLARE(FAudioDriver_PortAudio, FAudioDriver);

public:
	FAudioDriver_PortAudio();
	virtual ~FAudioDriver_PortAudio();

	virtual bool Install(const FAudioInitInfo& InitInfo) override;
	virtual void Uninstall() override;
	virtual void Start() override;
	virtual void Stop() override;
	virtual bool IsStarted() override;
	virtual float32 GetLoad() const override;
	virtual FString GetInstalledApi() const override { return m_InstalledApiName; }
	virtual FArray<FAudioApiInfo> EnumerateApi() const override;

	PaHostApiIndex GetHostApiIndex(const FAudioInitInfo& InitInfo, bool& bOutExclusive);

private:
	PaStream* m_pStream = nullptr;
	FString m_InstalledApiName;
};

F_CLASS_REGISTER_EX(FAudioDriver_PortAudio, "PortAudioDrv");

// ----------------------------------------------------------------
// Function:	PortAudioCallback
// Description:	Heart
// ----------------------------------------------------------------
static int PortAudioCallback(const void* /*pInputBuffer*/, void* pOutputBuffer, unsigned long nFrames, const PaStreamCallbackTimeInfo* /*pTimeInfo*/, PaStreamCallbackFlags /*Status*/, void* pUserData)
{
	FAudioDriver_PortAudio* pAudioDrv = (FAudioDriver_PortAudio*)pUserData;
	pAudioDrv->GetMixer().Mix((float32*)pOutputBuffer, nFrames, true);
	return 0;
}

// ----------------------------------------------------------------
// Function:	FAudioDriver
// Description:	N/A
// ----------------------------------------------------------------
FAudioDriver_PortAudio::FAudioDriver_PortAudio()
{
	const PaError ErrorCode = Pa_Initialize();
	if (ErrorCode != paNoError)
		FLog::Error("[PortAudioDrv] Pa_Initialize failed with error message '%s'", Pa_GetErrorText(ErrorCode));
}

// ----------------------------------------------------------------
// Function:	~FAudioDriver
// Description:	N/A
// ----------------------------------------------------------------
FAudioDriver_PortAudio::~FAudioDriver_PortAudio()
{
	Uninstall();
	Pa_Terminate();
}

// ----------------------------------------------------------------
// Function:	Install
// Description:	N/A
// ----------------------------------------------------------------
bool FAudioDriver_PortAudio::Install(const FAudioInitInfo& InitInfo)
{
	F_ASSERT(InitInfo.m_nChannels == 2);

	FLog::Info("[PortAudioDrv] Version: %s", Pa_GetVersionText());

	// Get active host API
	bool bExclusive = false;
	const PaHostApiIndex iHostApi = GetHostApiIndex(InitInfo, bExclusive);
	const PaHostApiInfo* pHostApiInfo = Pa_GetHostApiInfo(iHostApi);
	if (pHostApiInfo == nullptr)
	{
		FLog::Error("[PortAudioDrv] Pa_GetHostApiInfo failed");
		return false;
	}

	// Make sure there is a valid default device
	const PaDeviceIndex iDevice = pHostApiInfo->defaultOutputDevice;
	if (iDevice == paNoDevice)
	{
		FLog::Error("[PortAudioDrv] No audio device available");
		return false;
	}

	// Open steam
	{
		const PaDeviceInfo* pDeviceInfo = Pa_GetDeviceInfo(iDevice);

		PaStreamParameters StreamParams;
		FMemory::Zero(StreamParams);
		StreamParams.device = iDevice;
		StreamParams.channelCount = InitInfo.m_nChannels;
		StreamParams.sampleFormat = paFloat32;
		StreamParams.suggestedLatency = pDeviceInfo->defaultLowOutputLatency;

#ifdef F_PLATFORM_WINDOWS
		PaWasapiStreamInfo WasapiInfo;
		if (bExclusive && pHostApiInfo->type == paWASAPI)
		{
			FMemory::Zero(WasapiInfo);

			WasapiInfo.size = sizeof(PaWasapiStreamInfo);
			WasapiInfo.hostApiType = paWASAPI;
			WasapiInfo.version = 1;
			WasapiInfo.flags = paWinWasapiExclusive | paWinWasapiThreadPriority;
			WasapiInfo.threadPriority = eThreadPriorityProAudio;

			StreamParams.hostApiSpecificStreamInfo = &WasapiInfo;
		}
#endif

		const double SampleRate = InitInfo.m_SampleRate == F_AUDIO_DEFAULT_RATE ? pDeviceInfo->defaultSampleRate : double(InitInfo.m_SampleRate);
		const PaError ErrorCode = Pa_OpenStream(&m_pStream, 0, &StreamParams, SampleRate, paFramesPerBufferUnspecified, paClipOff, PortAudioCallback, this);
		if (ErrorCode != paNoError)
		{
			FLog::Error("[PortAudioDrv] Pa_OpenStream failed with error message '%s'", Pa_GetErrorText(ErrorCode));
			return false;
		}
	}

#ifdef F_PLATFORM_LINUX
	// Enable ALSA real-time scheduling
	if (pHostApiInfo->type == paALSA)
		PaAlsa_EnableRealtimeScheduling(m_pStream, true);
#endif

	m_InstalledApiName = pHostApiInfo->name;

	// Log API and stream info
	const PaStreamInfo* pStreamInfo = Pa_GetStreamInfo(m_pStream);
	FLog::Info("[PortAudioDrv] Installed successfully (API: %s, Sample Rate: %i Hz, Latency: %i ms)", pHostApiInfo->name, FMath::RoundToInt32(pStreamInfo->sampleRate), FMath::RoundToInt32(1000 * pStreamInfo->outputLatency));

	// Initialize mixer
	m_Mixer.Initialize(InitInfo.m_nChannels, FMath::RoundToInt32(pStreamInfo->sampleRate));

	return true;
}

// ----------------------------------------------------------------
// Function:	Uninstall
// Description:	N/A
// ----------------------------------------------------------------
void FAudioDriver_PortAudio::Uninstall()
{
	Pa_StopStream(m_pStream);
	Pa_CloseStream(m_pStream);

	m_pStream = nullptr;
	m_InstalledApiName.Clear();
}

// ----------------------------------------------------------------
// Function:	Start
// Description:	N/A
// ----------------------------------------------------------------
void FAudioDriver_PortAudio::Start()
{
	if (!IsStarted())
	{
		m_Mixer.ResetSampleClock();

		if (m_pStream)
			Pa_StartStream(m_pStream);
	}
}

// ----------------------------------------------------------------
// Function:	Stop
// Description:	N/A
// ----------------------------------------------------------------
void FAudioDriver_PortAudio::Stop()
{
	if (m_pStream)
		Pa_StopStream(m_pStream);
}

// ----------------------------------------------------------------
// Function:	IsStarted
// Description:	N/A
// ----------------------------------------------------------------
bool FAudioDriver_PortAudio::IsStarted()
{
	if (m_pStream)
		return Pa_IsStreamStopped(m_pStream) == 0;
	else
		return false;
}

// ----------------------------------------------------------------
// Function:	GetLoad
// Description:	N/A
// ----------------------------------------------------------------
float32 FAudioDriver_PortAudio::GetLoad() const
{
	if (m_pStream)
		return (float32)Pa_GetStreamCpuLoad(m_pStream);
	else
		return 0.0f;
}


// ----------------------------------------------------------------
// Function:	EnumerateApi
// Description:	N/A
// ----------------------------------------------------------------
FArray<FAudioApiInfo> FAudioDriver_PortAudio::EnumerateApi() const
{
	const PaHostApiIndex HostApiCount = Pa_GetHostApiCount();

	FArray<FAudioApiInfo> ApiList;
	ApiList.Reserve(HostApiCount + 1);

	for (PaHostApiIndex i = 0; i < HostApiCount; i++)
	{
		const PaHostApiInfo* pHostApi = Pa_GetHostApiInfo(i);
		if (pHostApi)
		{
			FAudioApiInfo ApiInfo;
			ApiInfo.m_Name = pHostApi->name;
			ApiInfo.m_PlatformApi = i;

#ifdef F_PLATFORM_WINDOWS
			ApiInfo.m_Name.Replace("Windows ", "");
#endif

			ApiList.PushBack(ApiInfo);

#ifdef F_PLATFORM_WINDOWS
			// Add exclusive WASAPI to the list
			if (pHostApi->type == paWASAPI)
			{
				ApiInfo.m_Name += " Exclusive";
				ApiInfo.m_PlatformApi |= PORTAUDIO_EXCLUSIVE_BIT;
				ApiList.PushBack(ApiInfo);
			}
#endif
		}
	}

	return ApiList;
}

// ----------------------------------------------------------------
// Class:		GetHostApiIndex
// Description:	N/A
// ----------------------------------------------------------------
PaHostApiIndex FAudioDriver_PortAudio::GetHostApiIndex(const FAudioInitInfo& InitInfo, bool& bOutExclusive)
{
	if (InitInfo.m_PlatformApi != F_AUDIO_DEFAULT_API)
	{
		const auto nHostApi = Pa_GetHostApiCount();
		const auto iHostApi = InitInfo.m_PlatformApi & (PORTAUDIO_EXCLUSIVE_BIT - 1);

		if (iHostApi >= 0 && iHostApi < nHostApi)
		{
			bOutExclusive = (InitInfo.m_PlatformApi & PORTAUDIO_EXCLUSIVE_BIT) != 0;
			return PaHostApiIndex(iHostApi);
		}
	}

	bOutExclusive = false;

#ifdef F_PLATFORM_WINDOWS
	return Pa_HostApiTypeIdToHostApiIndex(paWASAPI);
#else
	return Pa_GetDefaultHostApi();
#endif
}
