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

	virtual bool Install(FAudioFormat Format, int SuggestedLatency) override;
	virtual void Uninstall() override;
	virtual FMixer& GetMixer() override { return m_Mixer; }
	virtual FAudioDriverInfo GetInfo() const override;

	int GetNumChannels() const { return (int)m_Format; }
	int GetFramesFromTime(int ms) const { return m_Mixer.GetSampleRate() * ms / 1000; }
	int GetFramesFromTime(fp32 ms) const { return FMath::RoundInt(m_Mixer.GetSampleRate() * ms / 1000.0f); }

	void MixerCallback(int16* pOutput, int nFrames);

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
	pAudioDrv->MixerCallback((int16*)pOutputBuffer, nFrames);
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
bool FAudioDriver_PortAudio::Install(FAudioFormat Format, int SuggestedLatency)
{
	F_ASSERT2(Format == FAudioFormat::STEREO, "Only stereo format supported");

	m_Format = Format;

	FLog::Info("[PortAudioDrv] Using '%s'", Pa_GetVersionText());

	// Initialize Portaudio
	int Status = Pa_Initialize();
	if (Status != paNoError)
	{
		FLog::Error("[PortAudioDrv] Pa_Initialize failed with error '%s'\n", Pa_GetErrorText(Status));
		return false;
	}

	// Open Stream
	const int32 nFrames = 128;
	const int32 nSamples = nFrames * GetNumChannels();

	PaStreamParameters StreamParams;
	StreamParams.device = Pa_GetDefaultOutputDevice();
	StreamParams.channelCount = GetNumChannels();
	StreamParams.sampleFormat = paInt16;
	StreamParams.hostApiSpecificStreamInfo = nullptr;

	const PaDeviceInfo* pDeviceInfo = Pa_GetDeviceInfo(StreamParams.device);
	StreamParams.suggestedLatency = SuggestedLatency > 0 ? SuggestedLatency / 1000.0 : pDeviceInfo->defaultLowOutputLatency;

	Status = Pa_OpenStream(&m_pStream, 0, &StreamParams, pDeviceInfo->defaultSampleRate, nFrames, paDitherOff, PortAudioCallback, this);
	if (Status != paNoError)
	{
		FLog::Error("[PortAudioDrv] Pa_OpenStream failed with error '%s'\n", Pa_GetErrorText(Status));
		return false;
	}

#ifdef F_PLATFORM_LINUX
	// Enable ALSA real-time scheduling
	PaAlsa_EnableRealtimeScheduling(m_pStream, true);
#endif

	// Print stream information
	const PaHostApiInfo* pHostAPI = Pa_GetHostApiInfo( Pa_GetDefaultHostApi() );
	const PaStreamInfo* pStreamInfo = Pa_GetStreamInfo(m_pStream);
	FLog::Info("[PortAudioDrv] Device '%s', API '%s', %i channels, %i Hz, %i ms latency", pDeviceInfo->name, pHostAPI->name, pDeviceInfo->maxOutputChannels, (int)pStreamInfo->sampleRate, int(1000*pStreamInfo->outputLatency));

	// Initialize mixer
	m_Mixer.Initialize(nFrames, GetNumChannels(), FMath::RoundInt(pStreamInfo->sampleRate));

	// Start stream
	Pa_StartStream(m_pStream);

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
}

// ----------------------------------------------------------------
// Function:	MixerCallback
// Description: N/A
// ----------------------------------------------------------------
void FAudioDriver_PortAudio::MixerCallback(int16* pOutput, int nFrames)
{
	// Mix
	const int32* pMixBuffer = m_Mixer.Mix(nFrames);

	// Fill output buffer
	const int VolumeReduction = 10;
	int nSamples = nFrames * GetNumChannels();

	while (nSamples--)
		*pOutput++ = *pMixBuffer++ >> VolumeReduction;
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
