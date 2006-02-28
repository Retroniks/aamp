// ----------------------------------------------------------------
// File: soundserver_portaudio.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <framework/sound/portaudio/portaudio.h>

#include <foo/base/memory.h>
#include <framework/base/log.h>
#include <framework/math/math.h>
#include "module/module.h"
#include "mixer/mixer.h"
#include "mixer/mixereffect.h"
#include "soundserver.h"

using namespace NFramework;

#define MACRO_CALL_MEMBER(Object, Func)  ((Object).*(Object.Func))

//
// Sound Server using PortAudio
//
class CSoundServer_PortAudio : public CSoundServer
{
public:
	CSoundServer_PortAudio();
	~CSoundServer_PortAudio();

	bool					Start(int, int, int);
	bool					Halt();

	int						GetNumVoices() const;
	fp32					GetCPULoad() const;

	void					InitMixer();
	void					MixerCallback(int16 *, uint32);

	CMixer					m_Mixer;
	TStaticVector<int32>	m_MixBuffer;

	PortAudioStream*		m_pStream;
};
//MACRO_REGISTER_CLASS(CSoundServer_PortAudio, "framework/soundserver");

static CSoundServer_PortAudio *g_pSoundServer = 0x0;

// ----------------------------------------------------------------
// Name:		Callback
// Description: Heart
// ----------------------------------------------------------------
static int Callback(void *pInputBuffer, void *pOutputBuffer, uint32 Samples, PaTimestamp OutTime, void *pUserData)
{
	g_pSoundServer->MixerCallback((int16 *)pOutputBuffer, Samples);

    return 0;
}

// ----------------------------------------------------------------
// Name:		None
// Description: None
// ----------------------------------------------------------------
CSoundServer_PortAudio::CSoundServer_PortAudio()
{
	g_pSoundServer = this;
	m_pStream = 0x0;
	m_pModule = 0x0;

#ifdef ENABLE_DSP_EFFECTS
	m_pEffect = 0x0;
#endif
}

// ----------------------------------------------------------------
// Name:		None
// Description: None
// ----------------------------------------------------------------
CSoundServer_PortAudio::~CSoundServer_PortAudio()
{
	Halt();
	g_pSoundServer = 0x0;
}

// ----------------------------------------------------------------
// Name:		InitMixer
// Description: None
// ----------------------------------------------------------------
void CSoundServer_PortAudio::InitMixer()
{
	m_MixBuffer.SetLength(m_SoundFormat.m_BufferSize, 0);

	m_Mixer.Init(m_SoundFormat.m_SampleRate, m_SoundFormat.m_FormatChannels);
	m_MixerVolume = 2;
}

// ----------------------------------------------------------------
// Name:		Start
// Description: None
// ----------------------------------------------------------------
bool CSoundServer_PortAudio::Start(int SampleRate, int FormatChannels, int BufferSize)
{
	if (m_Started)
	{
		CLog::Write("Sound Server already started. Halting...\n");
		Halt();
	}

	CLog::Write("Starting Sound Server\n");
	CLog::Write("  Initializing...\n");

	// Create Stream
	m_SoundFormat.m_SampleRate = SampleRate;

	if (FormatChannels == 1)
		m_SoundFormat.m_FormatChannels = 1;
	else if (FormatChannels == 2)
		m_SoundFormat.m_FormatChannels = 2;
	else
		return false;

	m_SoundFormat.m_BufferSize = BufferSize * m_SoundFormat.m_FormatChannels;

	// Initialize Portaudio
	int Status = Pa_Initialize();

	if (Status != paNoError)
	{
		CLog::Write("  Failed: \"%s\"\n", Pa_GetErrorText(Status));
		return false;
	}

	// Open Stream
	CLog::Write("  Open Stream: %i Hz, %s\n", SampleRate, FormatChannels == 1 ? "Mono" : "Stereo");

	Status = Pa_OpenDefaultStream(
				&m_pStream,
				0,
				m_SoundFormat.m_FormatChannels,
				paInt16,
				m_SoundFormat.m_SampleRate,
				BufferSize,
				0,
				Callback,
				0x0);

	if (Status != paNoError)
	{
		CLog::Write("  Failed: \"%s\"\n", Pa_GetErrorText(Status));
		return false;
	}

	// Initialize Mixer
	InitMixer();

	Pa_StartStream(m_pStream);
	m_Started = true;

	return true;
}

// ----------------------------------------------------------------
// Name:		Halt
// Description: None
// ----------------------------------------------------------------
bool CSoundServer_PortAudio::Halt()
{
	if (m_Started == false)
		return false;

	m_pModule = 0x0;
	m_Started = false;

	Pa_StopStream(m_pStream);
	Pa_CloseStream(m_pStream);
	Pa_Terminate();

	m_VoiceLumps.DeleteAndClear();
	m_MixBuffer.Clear();

	return true;
}

// ----------------------------------------------------------------
// Name:		GetCPULoad
// Description: None
// ----------------------------------------------------------------
fp32 CSoundServer_PortAudio::GetCPULoad() const
{
	return fp32(100 * Pa_GetCPULoad(m_pStream));
}

// ----------------------------------------------------------------
// Name:		MixerCallback
// Description: None
// ----------------------------------------------------------------
void CSoundServer_PortAudio::MixerCallback(int16 *pOutput, uint32 Samples)
{
	static int32 TimeCounter;

	// Module player
	if (m_pModule && m_pModule->IsPlaying())
	{
		// Some Sample Rate -> BPM Conversion
		TimeCounter += Samples * g_pSoundServer->m_pModule->GetBPM() << 1;

		if (TimeCounter >= m_SoundFormat.m_SampleRate * 5)
		{
			TimeCounter -= m_SoundFormat.m_SampleRate * 5;
			m_pModule->Player();
		}
	}

	int32 *pMixBuffer = m_MixBuffer.LinearAddress();

	// Make silence
	NFoo::MemorySet(pMixBuffer, 0, sizeof(*pMixBuffer) * m_SoundFormat.m_BufferSize);

	// Mix channels
	for (int i = 0; i < m_VoiceLumps.Length(); i++)
		MACRO_CALL_MEMBER(m_Mixer, Mix)(pMixBuffer, m_SoundFormat.m_BufferSize, m_VoiceLumps[i]->m_Voices.LinearAddress(), m_VoiceLumps[i]->m_Voices.Length());

	// Fill output buffer
#ifdef ENABLE_DSP_EFFECTS
	if (m_pEffect)
	{
		if (m_SoundFormat.m_FormatChannels == 1)
		{
			for (int i = 0; i < m_SoundFormat.m_BufferSize; i++)
			{
				m_pEffect->Process(pMixBuffer[i], pMixBuffer[i]);
				*pOutput++ = int16(Clamp(pMixBuffer[i] >> m_MixerVolume, -0x8000, 0x7FFF));
			}
		}
		else
		{
			for (int i = 0; i < m_SoundFormat.m_BufferSize; i += 2)
			{
				m_pEffect->Process(pMixBuffer[i], pMixBuffer[i+1], pMixBuffer[i], pMixBuffer[i+1]);
				*pOutput++ = int16(Clamp(pMixBuffer[i] >> m_MixerVolume, -0x8000, 0x7FFF));
				*pOutput++ = int16(Clamp(pMixBuffer[i+1] >> m_MixerVolume, -0x8000, 0x7FFF));
			}
		}
	}
	else
		for (int i = 0; i < m_SoundFormat.m_BufferSize; i++)
			*pOutput++ = int16(Clamp(*pMixBuffer++ >> m_MixerVolume, -0x8000, 0x7FFF));
#else
	for (int i = 0; i < m_SoundFormat.m_BufferSize; i++)
		*pOutput++ = int16(Clamp(*pMixBuffer++ >> m_MixerVolume, -0x8000, 0x7FFF));
#endif
}
