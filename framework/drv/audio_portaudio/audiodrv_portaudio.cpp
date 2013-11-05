// ----------------------------------------------------------------
// File: audiodrv_portaudio.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#ifdef F_AUDIODRIVER_PORTAUDIO

#include <sdk/portaudio/portaudio.h>
#include <framework/base/adt/array.h>
#include <framework/base/sys/sys.h>
#include <framework/base/conc/mutex.h>
#include <framework/audio/mixer/mixerdsp.h>
#include <framework/audio/mixer/mixer.h>
#include <framework/audio/audiodrv.h>

#ifdef F_PLATFORM_LINUX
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

	virtual bool Install(FAudioFormat Format, int SampleRate);
	virtual void Uninstall();

	virtual FVoicePool* CreateVoicePool(int nChannels);
	virtual bool DestroyVoicePool(FVoicePool*);

	virtual void SetMusic(FMusic*);

	virtual FAudioDriverInfo GetInfo() const;

	int32 GetNumChannels() const;
	int32 GetNumPlayingVoices() const;
	int32 GetFramesFromTime(int ms) const;
	int32 GetFramesFromTime(fp32 ms) const;

	void MixerCallback(int16* pOutput, int nFrames);

private:
	FArrayPOD<FVoicePool*>	m_VoicePools;
	FVoiceMixer m_Mixer;
	FMusic* m_pMusic;
	FMutexReentrant m_Mutex;

	int32 m_SampleRate;
	FAudioFormat m_Format;

	PaStream* m_pStream;
};

F_CLASS_REGISTER_EX(FAudioDriver_PortAudio, "PortAudioDrv");

// ----------------------------------------------------------------
// Function:	PortAudioCallback
// Description: Heart
// ----------------------------------------------------------------
static int PortAudioCallback(const void* pInputBuffer, void* pOutputBuffer, unsigned long nFrames, const PaStreamCallbackTimeInfo* pTimeInfo, PaStreamCallbackFlags Status, void* pData)
{
	static_cast<FAudioDriver_PortAudio*>(pData)->MixerCallback((int16*)pOutputBuffer, nFrames);
	return 0;
}

// ----------------------------------------------------------------
// Function:	FAudioDriver
// Description: N/A
// ----------------------------------------------------------------
FAudioDriver_PortAudio::FAudioDriver_PortAudio()
{
	m_pStream = nullptr;
	m_SampleRate = 0;
}

// ----------------------------------------------------------------
// Function:	~FAudioDriver
// Description: N/A
// ----------------------------------------------------------------
FAudioDriver_PortAudio::~FAudioDriver_PortAudio()
{
	Uninstall();

	F_SCOPE_LOCK_MUTEX(m_Mutex);

	for (int i = 0; i < m_VoicePools.GetLength(); i++)
		FDelete m_VoicePools[i];

	m_VoicePools.Clear();
}

// ----------------------------------------------------------------
// Function:	Install
// Description: N/A
// ----------------------------------------------------------------
bool FAudioDriver_PortAudio::Install(FAudioFormat Format, int SampleRate)
{
	F_ASSERT2(Format == F_AUDIO_FMT_STEREO, "Only stereo format are supported.");

	m_pMusic = nullptr;
	m_Format = Format;
	m_SampleRate = SampleRate;

#ifdef MIXER_DSP
//	g_pGlobalPostEffect = nullptr;
#endif

#ifdef F_CONFIG_DEBUG
	FTraceMessage("[PortAudioDrv] Using '%s'\n", Pa_GetVersionText());
#endif

	// Initialize Portaudio
	int Status = Pa_Initialize();

	if (Status != paNoError)
	{
		FTraceMessage("[PortAudioDrv] Pa_Initialize failed with error '%s'\n", Pa_GetErrorText(Status));
		return false;
	}

	// Open Stream
	PaStreamParameters StreamParams;

	const int32 nFrames = 128;
	const int32 nSamples = nFrames * GetNumChannels();

	StreamParams.device = Pa_GetDefaultOutputDevice();
	StreamParams.channelCount = GetNumChannels();
	StreamParams.sampleFormat = paInt16;
	StreamParams.hostApiSpecificStreamInfo = nullptr;

#ifdef F_PLATFORM_WINDOWS
	StreamParams.suggestedLatency = PaTime(2 * nSamples) / PaTime(SampleRate);
#else
	StreamParams.suggestedLatency = PaTime(30 * nSamples) / PaTime(SampleRate);
#endif

	Status = Pa_OpenStream(&m_pStream, 0, &StreamParams, SampleRate, nFrames, 0, PortAudioCallback, this);

	if (Status != paNoError)
	{
		FTraceMessage("[PortAudioDrv] Pa_OpenStream failed with error '%s'\n", Pa_GetErrorText(Status));
		return false;
	}

#ifdef F_PLATFORM_LINUX
	// Enable ALSA real-time scheduling
	PaAlsa_EnableRealtimeScheduling(m_pStream, true);
#endif

#ifdef F_CONFIG_DEBUG
	// Print stream information
	const PaHostApiInfo* pHostAPI = Pa_GetHostApiInfo( Pa_GetDefaultHostApi() );
	const PaStreamInfo* pStreamInfo = Pa_GetStreamInfo(m_pStream);
	const PaDeviceInfo* pDeviceInfo = Pa_GetDeviceInfo( Pa_GetDefaultOutputDevice() );
	FTraceMessage("[PortAudioDrv] Device '%s', API '%s', %i channels, %i Hz, %i ms latency\n", pDeviceInfo->name, pHostAPI->name, pDeviceInfo->maxOutputChannels, (int)pStreamInfo->sampleRate, int(1000*pStreamInfo->outputLatency));
#endif

	// Initialize Mixer
	m_Mixer.Init(nSamples, m_SampleRate);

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

	m_pMusic = nullptr;
}

// ----------------------------------------------------------------
// Function:	CreateVoicePool
// Description: N/A
// ----------------------------------------------------------------
FVoicePool* FAudioDriver_PortAudio::CreateVoicePool(int nChannels)
{
	FVoicePool* pVoicePool = FNew FVoicePool(nChannels);
	F_SCOPE_LOCK_MUTEX(m_Mutex);
	
	m_VoicePools.PushBack(pVoicePool);

	return pVoicePool;
}

// ----------------------------------------------------------------
// Function:	DestroyVoicePool
// Description: N/A
// ----------------------------------------------------------------
bool FAudioDriver_PortAudio::DestroyVoicePool(FVoicePool* pVoicePool)
{
	int i = m_VoicePools.Find(pVoicePool);

	if (i > -1)
	{
		F_SCOPE_LOCK_MUTEX(m_Mutex);

		FDelete pVoicePool;
		m_VoicePools.RemoveAtSwap(i);

		return true;
	}

	return false;
}

// ----------------------------------------------------------------
// Function:	SetMusic
// Description: N/A
// ----------------------------------------------------------------
void FAudioDriver_PortAudio::SetMusic(FMusic* pCallback)
{
	if (pCallback)
		m_pMusic = pCallback;
	else
		m_pMusic = nullptr;
}

// ----------------------------------------------------------------
// Function:	GetFramesFromTime
// Description: N/A
// ----------------------------------------------------------------
int32 FAudioDriver_PortAudio::GetFramesFromTime(int ms) const
{
	return m_SampleRate * ms / 1000;
}

// ----------------------------------------------------------------
// Function:	GetFramesFromTime
// Description: N/A
// ----------------------------------------------------------------
int32 FAudioDriver_PortAudio::GetFramesFromTime(fp32 ms) const
{
	return int(m_SampleRate * ms / 1000 + 0.5f);
}

// ----------------------------------------------------------------
// Function:	GetNumChannels
// Description: N/A
// ----------------------------------------------------------------
int32 FAudioDriver_PortAudio::GetNumChannels() const
{
	return (int)m_Format;
}

// ----------------------------------------------------------------
// Function:	GetNumPlayingVoices
// Description: N/A
// ----------------------------------------------------------------
int32 FAudioDriver_PortAudio::GetNumPlayingVoices() const
{
	int n = 0;

	for (int i = 0; i < m_VoicePools.GetLength(); i++)
	{
		for (int j = 0; j < m_VoicePools[i]->GetNumVoices(); j++)
			if (m_VoicePools[i]->GetVoice(j)->IsEnabled())
				n++;
	}

	return n;
}

// ----------------------------------------------------------------
// Function:	MixerCallback
// Description: N/A
// ----------------------------------------------------------------
void FAudioDriver_PortAudio::MixerCallback(int16* pOutput, int nFrames)
{
	const int ClipMin = -0x8000;
	const int ClipMax = 0x7FFF;
	const int VolumeReduction = 2;

	// Music player
	if (m_pMusic)
	{
		// Sample Rate -> BPM conversion
		static int32 Counter;
		Counter += nFrames * m_pMusic->GetBPM() << 1;

		if (Counter >= m_SampleRate * 5)
		{
			Counter -= m_SampleRate * 5;
			m_pMusic->Tick();
		}
	}

	// Number of samples
	int nSamples = nFrames * GetNumChannels();
	F_ASSERT(nSamples <= m_Mixer.m_MixBuffer.GetLength());

	int32* pMixBuffer = m_Mixer.m_MixBuffer.GetPtr();
	FVoicePool** ppVoicePools = m_VoicePools.GetPtr();

	// Make silence
	FMemZero(pMixBuffer, sizeof(*pMixBuffer) * nSamples);

	// Mix voice pools
	m_Mutex.Lock();
	for (int i = m_VoicePools.GetLength(); i--;)
		m_Mixer.MixStereo(pMixBuffer, nSamples, ppVoicePools[i]->GetVoiceArray(), ppVoicePools[i]->GetNumVoices());
	m_Mutex.Unlock();

	// Fill output buffer
#ifdef MIXER_DSP
	/*
	if (g_pGlobalPostEffect)
	{
	if (g_StreamFormat.m_NumChannels == 1)
	{
	for (int i = 0; i < nSamples; i++)
	{
	g_pGlobalPostEffect->Process(pMixBuffer[i], pMixBuffer[i]);
	*pOutput++ = (int16)FClamp(pMixBuffer[i] >> VolumeReduction, ClipMin, ClipMax);
	}
	}
	else
	{
	for (int i = 0; i < nSamples; i += 2)
	{
	g_pGlobalPostEffect->Process(pMixBuffer[i], pMixBuffer[i+1], pMixBuffer[i], pMixBuffer[i+1]);
	*pOutput++ = (int16)FClamp(pMixBuffer[i] >> VolumeReduction, ClipMin, ClipMax);
	*pOutput++ = (int16)FClamp(pMixBuffer[i+1] >> VolumeReduction, ClipMin, ClipMax);
	}
	}
	}
	else
	*/
	for (int i = 0; i < nSamples; i++)
		*pOutput++ = (int16)FClamp(*pMixBuffer++ >> VolumeReduction, ClipMin, ClipMax);
#else
	int BitShift = VolumeReduction + /*VolumeBits*/7; // FIXME!!!

	for (int i = 0; i < nSamples; i++)
		*pOutput++ = (int16)FClamp(*pMixBuffer++ >> BitShift, ClipMin, ClipMax);
#endif
}

// ----------------------------------------------------------------
// Function:	GetInfo
// Description: N/A
// ----------------------------------------------------------------
FAudioDriverInfo FAudioDriver_PortAudio::GetInfo() const
{
	FAudioDriverInfo Info;
	Info.m_Format = m_Format;
	Info.m_SampleRate = m_SampleRate;
	Info.m_nPlayingVoices = GetNumPlayingVoices();
	return Info;
}

#endif
