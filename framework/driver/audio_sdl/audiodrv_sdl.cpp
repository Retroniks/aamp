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

	virtual FVoicePool* CreateVoicePool(int nChannels) override;
	virtual bool DestroyVoicePool(FVoicePool*) override;

	virtual void SetBGMCallback(FMusicCallback*) override;

	virtual FAudioDriverInfo GetInfo() const override;

	int32 GetNumChannels() const;
	int32 GetNumPlayingVoices() const;
	int32 GetFramesFromTime(int ms) const;
	int32 GetFramesFromTime(fp32 ms) const;

	void MixerCallback(int16* pOutput, int nFrames);

private:
	FArrayPOD<FVoicePool*>	m_VoicePools;
	FMixer m_Mixer;
	FMusicCallback* m_pMusic;
	FMutex m_Mutex;

	int32 m_SampleRate;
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
	pAudioDrv->MixerCallback((int16*)pOutputBuffer, nBytes / (2 * pAudioDrv->GetNumChannels()));
}

// ----------------------------------------------------------------
// Function:	FAudioDriver
// Description: N/A
// ----------------------------------------------------------------
FAudioDriver_SDL::FAudioDriver_SDL()
{
	m_SampleRate = 0;
}

// ----------------------------------------------------------------
// Function:	~FAudioDriver
// Description: N/A
// ----------------------------------------------------------------
FAudioDriver_SDL::~FAudioDriver_SDL()
{
	Uninstall();

	F_CRITICAL_SECTION_SCOPE(m_Mutex);

	for (int i = 0; i < m_VoicePools.GetNum(); i++)
		delete m_VoicePools[i];

	m_VoicePools.Clear();
}

// ----------------------------------------------------------------
// Function:	Install
// Description: N/A
// ----------------------------------------------------------------
bool FAudioDriver_SDL::Install(FAudioFormat Format, int SuggestedLatency)
{
	F_ASSERT2(Format == F_AUDIO_FMT_STEREO, "Only stereo format are supported.");

	m_pMusic = nullptr;
	m_Format = Format;

	SDL_AudioSpec AudioSpecDesired;
	SDL_AudioSpec AudioSpecObtained;
	AudioSpecDesired.freq = 44100;
	AudioSpecDesired.format = AUDIO_S16;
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
	m_SampleRate = AudioSpecObtained.rate;
	m_Mixer.Initialize(AudioSpecObtained.samples * GetNumChannels(), m_SampleRate);

	// Start stream
	SDL_PauseAudio(false);

	return true;
}

// ----------------------------------------------------------------
// Function:	Uninstall
// Description: N/A
// ----------------------------------------------------------------
void FAudioDriver_SDL::Uninstall()
{
	SDL_PauseAudio(true);
	SDL_CloseAudio();

	m_pMusic = nullptr;
}

// ----------------------------------------------------------------
// Function:	CreateVoicePool
// Description: N/A
// ----------------------------------------------------------------
FVoicePool* FAudioDriver_SDL::CreateVoicePool(int nChannels)
{
	FVoicePool* pVoicePool = new FVoicePool(nChannels);
	F_CRITICAL_SECTION_SCOPE(m_Mutex);
	
	m_VoicePools.PushBack(pVoicePool);

	return pVoicePool;
}

// ----------------------------------------------------------------
// Function:	DestroyVoicePool
// Description: N/A
// ----------------------------------------------------------------
bool FAudioDriver_SDL::DestroyVoicePool(FVoicePool* pVoicePool)
{
	int i = m_VoicePools.Find(pVoicePool);

	if (i > -1)
	{
		F_CRITICAL_SECTION_SCOPE(m_Mutex);

		delete pVoicePool;
		m_VoicePools.RemoveAtSwap(i);

		return true;
	}

	return false;
}

// ----------------------------------------------------------------
// Function:	SetBGMCallback
// Description: N/A
// ----------------------------------------------------------------
void FAudioDriver_SDL::SetBGMCallback(FMusicCallback* pCallback)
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
int32 FAudioDriver_SDL::GetFramesFromTime(int ms) const
{
	return m_SampleRate * ms / 1000;
}

// ----------------------------------------------------------------
// Function:	GetFramesFromTime
// Description: N/A
// ----------------------------------------------------------------
int32 FAudioDriver_SDL::GetFramesFromTime(fp32 ms) const
{
	return FMath::RoundInt(m_SampleRate * ms / 1000.0f);
}

// ----------------------------------------------------------------
// Function:	GetNumChannels
// Description: N/A
// ----------------------------------------------------------------
int32 FAudioDriver_SDL::GetNumChannels() const
{
	return (int)m_Format;
}

// ----------------------------------------------------------------
// Function:	GetNumPlayingVoices
// Description: N/A
// ----------------------------------------------------------------
int32 FAudioDriver_SDL::GetNumPlayingVoices() const
{
	int n = 0;

	for (int i = 0; i < m_VoicePools.GetNum(); i++)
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
void FAudioDriver_SDL::MixerCallback(int16* pOutput, int nFrames)
{
	const int ClipMin = -0x8000;
	const int ClipMax = 0x7FFF;
	const int VolumeReduction = 2;

	// Music player
	if (m_pMusic)
	{
		// Sample Rate -> BPM conversion
		static int32 Counter;
		Counter += nFrames * m_pMusic->GetTempo() << 1;

		if (Counter >= m_SampleRate * 5)
		{
			Counter -= m_SampleRate * 5;
			m_pMusic->RenderTick();
		}
	}

	// Number of samples
	const int nSamples = nFrames * GetNumChannels();
	F_ASSERT(nSamples <= m_Mixer.m_MixBuffer.GetNum());

	int32* pMixBuffer = m_Mixer.m_MixBuffer.GetPtr();
	FVoicePool** ppVoicePools = m_VoicePools.GetPtr();

	// Make silence
	FMemZero(pMixBuffer, sizeof(*pMixBuffer) * nSamples);

	// Mix voice pools
	m_Mutex.Lock();
	for (int i = m_VoicePools.GetNum(); i--;)
		m_Mixer.MixStereo(pMixBuffer, nSamples, ppVoicePools[i]->GetVoiceArray(), ppVoicePools[i]->GetNumVoices());
	m_Mutex.Unlock();

	// Fill output buffer
#ifdef MIXER_DSP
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
FAudioDriverInfo FAudioDriver_SDL::GetInfo() const
{
	FAudioDriverInfo Info;
	Info.m_Format = m_Format;
	Info.m_SampleRate = m_SampleRate;
	Info.m_nPlayingVoices = GetNumPlayingVoices();
	return Info;
}
