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

#if defined F_PLATFORM_LINUX
#	include <pa_linux_alsa.h>
#endif

// ----------------------------------------------------------------
// Class:		FAudioDriver_PortAudio
// Description: N/A
// ----------------------------------------------------------------
class FAudioDriver_PortAudio : public FAudioDriver
{
	F_CLASS_DECLARE(FAudioDriver_PortAudio, FAudioDriver);

public:
	FAudioDriver_PortAudio();
	virtual ~FAudioDriver_PortAudio();

	virtual bool Install(const LInitInfo& InitInfo) override;
	virtual void Uninstall() override;
	virtual void Start() override;
	virtual void Stop() override;
	virtual bool IsStarted() override;
	virtual fp32 GetLoad() const override;
	virtual LPlatformInfo GetPlatformInfo() const override;

	PaHostApiIndex GetHostApiIndex(const LInitInfo& InitInfo);

private:
	PaStream* m_pStream = nullptr;
};

F_CLASS_REGISTER_EX(FAudioDriver_PortAudio, "PortAudioDrv");

// ----------------------------------------------------------------
// Function:	PortAudioCallback
// Description: Heart
// ----------------------------------------------------------------
static int PortAudioCallback(const void* pInputBuffer, void* pOutputBuffer, unsigned long nFrames, const PaStreamCallbackTimeInfo* pTimeInfo, PaStreamCallbackFlags Status, void* pUserData)
{
	FAudioDriver_PortAudio* pAudioDrv = (FAudioDriver_PortAudio*)pUserData;
	pAudioDrv->GetMixer().Mix((fp32*)pOutputBuffer, nFrames, false);
	return 0;
}

// ----------------------------------------------------------------
// Function:	FAudioDriver
// Description: N/A
// ----------------------------------------------------------------
FAudioDriver_PortAudio::FAudioDriver_PortAudio()
{
	const PaError ErrorCode = Pa_Initialize();
	if (ErrorCode != paNoError)
		FLog::Error("[PortAudioDrv] Pa_Initialize failed with error message '%s'", Pa_GetErrorText(ErrorCode));
}

// ----------------------------------------------------------------
// Function:	~FAudioDriver
// Description: N/A
// ----------------------------------------------------------------
FAudioDriver_PortAudio::~FAudioDriver_PortAudio()
{
	Uninstall();
	Pa_Terminate();
}

// ----------------------------------------------------------------
// Function:	Install
// Description: N/A
// ----------------------------------------------------------------
bool FAudioDriver_PortAudio::Install(const LInitInfo& InitInfo)
{
	F_ASSERT(InitInfo.nChannels == 2);

	FLog::Info("[PortAudioDrv] Version: %s", Pa_GetVersionText());

	// Get active host API
	const PaHostApiIndex iHostApi = GetHostApiIndex(InitInfo);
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
		StreamParams.device = iDevice;
		StreamParams.channelCount = InitInfo.nChannels;
		StreamParams.sampleFormat = paFloat32;
		StreamParams.hostApiSpecificStreamInfo = nullptr;
		StreamParams.suggestedLatency = pDeviceInfo->defaultLowOutputLatency;

		const PaError ErrorCode = Pa_OpenStream(&m_pStream, 0, &StreamParams, pDeviceInfo->defaultSampleRate, paFramesPerBufferUnspecified, paClipOff, PortAudioCallback, this);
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

	// Get obtained stream info
	const PaStreamInfo* pStreamInfo = Pa_GetStreamInfo(m_pStream);

	FLog::Info("[PortAudioDrv] Installed successfully (Backend: %s, Sample Rate: %i Hz, Latency: %i ms)", pHostApiInfo->name, FMath::RoundInt(pStreamInfo->sampleRate), FMath::RoundInt(1000 * pStreamInfo->outputLatency));

	// Initialize mixer
	m_Mixer.Initialize(InitInfo.nChannels, FMath::RoundInt(pStreamInfo->sampleRate));

	return true;
}

// ----------------------------------------------------------------
// Function:	Uninstall
// Description: N/A
// ----------------------------------------------------------------
void FAudioDriver_PortAudio::Uninstall()
{
	Pa_StopStream(m_pStream);
	Pa_CloseStream(m_pStream);

	m_pStream = nullptr;
}

// ----------------------------------------------------------------
// Function:	Start
// Description: N/A
// ----------------------------------------------------------------
void FAudioDriver_PortAudio::Start()
{
	if (m_pStream)
		Pa_StartStream(m_pStream);
}

// ----------------------------------------------------------------
// Function:	Stop
// Description: N/A
// ----------------------------------------------------------------
void FAudioDriver_PortAudio::Stop()
{
	if (m_pStream)
		Pa_StopStream(m_pStream);
}

// ----------------------------------------------------------------
// Function:	IsStarted
// Description: N/A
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
// Description: N/A
// ----------------------------------------------------------------
fp32 FAudioDriver_PortAudio::GetLoad() const
{
	if (m_pStream)
		return (fp32)Pa_GetStreamCpuLoad(m_pStream);
	else
		return 0.0f;
}

// ----------------------------------------------------------------
// Class:		GetDeviceInfo
// Description: N/A
// ----------------------------------------------------------------
FAudioDriver::LPlatformInfo FAudioDriver_PortAudio::GetPlatformInfo() const
{
	FAudioDriver::LPlatformInfo Info;

	auto HostApiCount = Pa_GetHostApiCount();
	for (decltype(HostApiCount) i = 0; i < HostApiCount; i++)
	{
		const PaHostApiInfo* pHostAPI = Pa_GetHostApiInfo(i);
		if (pHostAPI)
		{
			Info.m_SupportedAPIs.PushBack(pHostAPI->name);
		}
	}

	return Info;
}

// ----------------------------------------------------------------
// Class:		GetHostApiIndex
// Description: N/A
// ----------------------------------------------------------------
PaHostApiIndex FAudioDriver_PortAudio::GetHostApiIndex(const LInitInfo& InitInfo)
{
	if (!InitInfo.m_PlatformAPI.IsEmpty())
	{
		auto HostApiCount = Pa_GetHostApiCount();
		for (decltype(HostApiCount) i = 0; i < HostApiCount; i++)
		{
			const PaHostApiInfo* pHostAPI = Pa_GetHostApiInfo(i);
			if (pHostAPI && InitInfo.m_PlatformAPI == pHostAPI->name)
				return i;
		}
	}

	return Pa_GetDefaultHostApi();
}
