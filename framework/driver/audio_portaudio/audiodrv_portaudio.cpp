// ----------------------------------------------------------------
// File: audiodrv_portaudio.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#ifdef F_AUDIODRIVER_PORTAUDIO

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
	virtual FAudioDriverInfo GetInfo() const override;

	int GetNumChannels() const { return (int)m_Format; }
	int GetFramesFromTime(int ms) const { return m_Mixer.GetSampleRate() * ms / 1000; }
	int GetFramesFromTime(fp32 ms) const { return FMath::RoundInt(m_Mixer.GetSampleRate() * ms / 1000.0f); }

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

	FLog::Info("[PortAudioDrv] Using '%s'", Pa_GetVersionText());

	// Initialize Portaudio
	int Status = Pa_Initialize();
	if (Status != paNoError)
	{
		FLog::Error("[PortAudioDrv] Pa_Initialize failed with error '%s'", Pa_GetErrorText(Status));
		return false;
	}

	// Open Stream
	const int32 nFrames = 128;

	PaStreamParameters StreamParams;
	StreamParams.device = Pa_GetDefaultOutputDevice();
	StreamParams.channelCount = GetNumChannels();
	StreamParams.sampleFormat = paFloat32;
	StreamParams.hostApiSpecificStreamInfo = nullptr;

	// Check if we have a valid device
	if (StreamParams.device == paNoDevice)
	{
		FLog::Error("[PortAudioDrv] No audio device available");
		return false;
	}

	const PaDeviceInfo* pDeviceInfo = Pa_GetDeviceInfo(StreamParams.device);
	StreamParams.suggestedLatency = 0.001f;//SuggestedLatency > 0 ? SuggestedLatency / 1000.0 : pDeviceInfo->defaultLowOutputLatency;

	Status = Pa_OpenStream(&m_pStream, 0, &StreamParams, pDeviceInfo->defaultSampleRate, nFrames, paDitherOff, PortAudioCallback, this);
	if (Status != paNoError)
	{
		FLog::Error("[PortAudioDrv] Pa_OpenStream failed with error '%s'", Pa_GetErrorText(Status));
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

#endif
