// ----------------------------------------------------------------
// File: audiodrv_portaudio.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <sdk/portaudio/portaudio.h>
#include <framework/base/memory/memory.h>
#include <framework/base/container/array.h>
#include <framework/base/concurrency/mutex.h>
#include <framework/audio/mixer/mixer.h>
#include <framework/audio/audiodrv.h>

#if defined F_PLATFORM_WINDOWS
#	include <sdk/portaudio/pa_win_wasapi.h>
#elif defined F_PLATFORM_LINUX
#	include <sdk/portaudio/pa_linux_alsa.h>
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

	virtual bool Install(FAudioFormat Format) override;
	virtual void Uninstall() override;
	virtual void Start() override;
	virtual void Stop() override;
	virtual bool IsStopped() const override;
	virtual FMixer& GetMixer() override { return m_Mixer; }
	virtual fp32 GetLoad() const override;
	virtual FAudioDriverInfo GetInfo() const override;

	int GetNumChannels() const { return (int)m_Format; }

	void MixCallback(fp32* pOutput, int nFrames);

private:
	FMixer m_Mixer;
	FAudioFormat m_Format;
	PaStream* m_pStream;
};

F_CLASS_REGISTER_EX(FAudioDriver_PortAudio, "PortAudioDrv");

// ----------------------------------------------------------------
// Function:	PortAudioCallback
// Description: Heart
// ----------------------------------------------------------------
static int PortAudioCallback(const void* pInputBuffer, void* pOutputBuffer, unsigned long nFrames, const PaStreamCallbackTimeInfo* pTimeInfo, PaStreamCallbackFlags Status, void* pUserData)
{
	FAudioDriver_PortAudio* pAudioDrv = (FAudioDriver_PortAudio*)pUserData;
	pAudioDrv->MixCallback((fp32*)pOutputBuffer, nFrames);
	return 0;
}

// ----------------------------------------------------------------
// Function:	FAudioDriver
// Description: N/A
// ----------------------------------------------------------------
FAudioDriver_PortAudio::FAudioDriver_PortAudio()
{
	m_pStream = nullptr;
}

// ----------------------------------------------------------------
// Function:	~FAudioDriver
// Description: N/A
// ----------------------------------------------------------------
FAudioDriver_PortAudio::~FAudioDriver_PortAudio()
{
	Uninstall();
}

// ----------------------------------------------------------------
// Function:	Install
// Description: N/A
// ----------------------------------------------------------------
bool FAudioDriver_PortAudio::Install(FAudioFormat Format)
{
	F_ASSERT2(Format == FAudioFormat::STEREO, "Only stereo format supported");

	m_Format = Format;

	// Initialize PortAudio
	PaError ErrorCode = Pa_Initialize();
	if (ErrorCode != paNoError)
	{
		FLog::Error("[PortAudioDrv] Pa_Initialize failed with error message '%s'", Pa_GetErrorText(ErrorCode));
		return false;
	}

	FLog::Info("[PortAudioDrv] Using '%s'", Pa_GetVersionText());

	// Check if we have a valid device
	const PaDeviceIndex iDevice = Pa_GetDefaultOutputDevice();
	if (iDevice == paNoDevice)
	{
		FLog::Error("[PortAudioDrv] No audio device available");
		return false;
	}

	// Setup audio format
	const int nFramesPerBuffer = 128;
	const PaDeviceInfo* pDeviceInfo = Pa_GetDeviceInfo(iDevice);
	PaStreamParameters StreamParams;
	StreamParams.device = iDevice;
	StreamParams.channelCount = GetNumChannels();
	StreamParams.sampleFormat = paFloat32;
	StreamParams.hostApiSpecificStreamInfo = nullptr;
	StreamParams.suggestedLatency = pDeviceInfo->defaultLowOutputLatency;

	// Open device
	ErrorCode = Pa_OpenStream(&m_pStream, 0, &StreamParams, pDeviceInfo->defaultSampleRate, nFramesPerBuffer, paClipOff, PortAudioCallback, this);
	if (ErrorCode != paNoError)
	{
		FLog::Error("[PortAudioDrv] Pa_OpenStream failed with error message '%s'", Pa_GetErrorText(ErrorCode));
		return false;
	}

#ifdef F_PLATFORM_LINUX
	// Enable ALSA real-time scheduling
	PaAlsa_EnableRealtimeScheduling(m_pStream, true);
#endif

	// Print stream information
	const PaHostApiInfo* pHostAPI = Pa_GetHostApiInfo( Pa_GetDefaultHostApi() );
	const PaStreamInfo* pStreamInfo = Pa_GetStreamInfo(m_pStream);
	FLog::Info("[PortAudioDrv] Device '%s', API '%s', %i channels, %i Hz, %i ms latency", pDeviceInfo->name, pHostAPI->name, pDeviceInfo->maxOutputChannels, FMath::RoundInt(pStreamInfo->sampleRate), FMath::RoundInt(1000 * pStreamInfo->outputLatency));

	// Initialize mixer
	m_Mixer.Initialize(GetNumChannels(), FMath::RoundInt(pStreamInfo->sampleRate));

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
	Pa_Terminate();

	m_pStream = nullptr;
}

// ----------------------------------------------------------------
// Function:	Start
// Description: N/A
// ----------------------------------------------------------------
void FAudioDriver_PortAudio::Start()
{
	F_ASSERT(m_pStream);
	Pa_StartStream(m_pStream);
}

// ----------------------------------------------------------------
// Function:	Stop
// Description: N/A
// ----------------------------------------------------------------
void FAudioDriver_PortAudio::Stop()
{
	F_ASSERT(m_pStream);
	Pa_StopStream(m_pStream);
}

// ----------------------------------------------------------------
// Function:	IsStopped
// Description: N/A
// ----------------------------------------------------------------
bool FAudioDriver_PortAudio::IsStopped() const
{
	F_ASSERT(m_pStream);
	return Pa_IsStreamStopped(m_pStream) != 0;
}

// ----------------------------------------------------------------
// Function:	MixCallback
// Description: N/A
// ----------------------------------------------------------------
void FAudioDriver_PortAudio::MixCallback(fp32* pOutput, int nFrames)
{
	m_Mixer.Mix(pOutput, nFrames);
}

// ----------------------------------------------------------------
// Function:	GetLoad
// Description: N/A
// ----------------------------------------------------------------
fp32 FAudioDriver_PortAudio::GetLoad() const
{
	return (fp32)Pa_GetStreamCpuLoad(m_pStream);
}

// ----------------------------------------------------------------
// Function:	GetInfo
// Description: N/A
// ----------------------------------------------------------------
FAudioDriverInfo FAudioDriver_PortAudio::GetInfo() const
{
	FAudioDriverInfo Info;
	Info.m_Format = m_Format;
	Info.m_SampleRate = m_Mixer.GetSampleRate();
	return Info;
}
