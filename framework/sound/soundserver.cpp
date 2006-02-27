// ----------------------------------------------------------------
// File: soundserver.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <foo/base/memory.h>
#include <framework/base/log.h>
#include <framework/math/math.h>
#include <framework/sound/portaudio/portaudio.h>
#include "module/module.h"
#include "mixer/mixer.h"
#include "mixer/mixereffect.h"
#include "soundserver.h"

using namespace NFramework;

#define MACRO_CALL_MEMBER(Object, Func)  ((Object).*(Object.Func))

//
// Sound Server using Port Audio (the best)
//
class CSoundServer_PortAudio : public ISoundServer
{
public:
	CSoundServer_PortAudio();
	~CSoundServer_PortAudio();

	bool							Start(int, int, int);
	bool							Halt();

	CVoiceLump*						AllocateVoices(int16);
	bool							ReleaseVoices(CVoiceLump *);
	void							AttachModule(IMusicModule *);

	void							SetMixerVolume(uint8 MixerVolume)										{ m_MixerVolume = MixerVolume; }
	fp32							GetMixerVolume()												const	{ return m_MixerVolume; }
	int								GetNumVoices()													const;
	fp32							GetCPULoad()													const;

	void							MixerCallback(int16 *, uint32);

	//
	void							InitMixer();

	CMixer							m_Mixer;
	TStaticVector<int32>			m_MixBuffer;
	uint8							m_MixerVolume;
	IMusicModule*					m_pModule;

	TVector<CVoiceLump*>			m_VoiceLumps;

	PortAudioStream*				m_pStream;
};
MACRO_REGISTER_CLASS(CSoundServer_PortAudio, "framework/soundserver");

CSoundServer_PortAudio *g_pSoundServer = 0x0;
ISoundServer* ISoundServer::ms_pInstance = 0x0;

// ----------------------------------------------------------------
// Name:		SetPostEffect
// Description: None
// ----------------------------------------------------------------
void ISoundServer::SetPostEffect(IMixerEffect *pEffect)
{
#ifdef ENABLE_DSP_EFFECTS
	m_pEffect = pEffect;
#endif
}



// ----------------------------------------------------------------
// Name:		None
// Description: None
// ----------------------------------------------------------------
CSound::CSound()
{
	m_PlayMode	= ISoundServer::EPlayMode_Normal;
	m_LoopStart = 0;
	m_LoopEnd	= 0;
	m_Channel	= -1;
	m_Volume	= 128;
	m_Pan		= 0;

	m_pData[0]	= 0x0;
	m_pData[1]	= 0x0;
}

int16 *pOutput = 0;

// ----------------------------------------------------------------
// Name:		Callback
// Description: Heart
// ----------------------------------------------------------------
static int Callback(void *pInputBuffer, void *pOutputBuffer, uint32 Samples, PaTimestamp OutTime, void *pUserData)
{
	g_pSoundServer->MixerCallback((int16 *)pOutputBuffer, Samples);

	pOutput = (int16 *)pOutputBuffer; 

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

	// Init PA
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

	int m = Pa_GetMinNumBuffers(128, 44100);

	if (Status != paNoError)
	{
		CLog::Write("  Failed: \"%s\"\n", Pa_GetErrorText(Status));
		return false;
	}

	// Init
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
// Name:		AllocateVoices
// Description: None
// ----------------------------------------------------------------
ISoundServer::CVoiceLump* CSoundServer_PortAudio::AllocateVoices(int16 Num)
{
	CVoiceLump *pVoices = new CVoiceLump;
	pVoices->m_Voices.SetLength(Num);

	m_VoiceLumps.InsertLast(pVoices);

	return pVoices;
}

// ----------------------------------------------------------------
// Name:		ReleaseVoices
// Description: None
// ----------------------------------------------------------------
bool CSoundServer_PortAudio::ReleaseVoices(CVoiceLump *pVoiceLump)
{
	int i = m_VoiceLumps.Find(pVoiceLump);

	if (i > -1)
	{
		SafeDelete(m_VoiceLumps[i]);
		m_VoiceLumps.EraseByIndex(i);

		return true;
	}

	return false;
}

// ----------------------------------------------------------------
// Name:		AttachModule
// Description: None
// ----------------------------------------------------------------
void CSoundServer_PortAudio::AttachModule(IMusicModule *pModule)
{
	if (m_Started && pModule && pModule->IsReady())
	{
		m_pModule = pModule;
		m_pModule->Start();
	}
}

// ----------------------------------------------------------------
// Name:		GetFreeChannel
// Description: None
// ----------------------------------------------------------------
int16 ISoundServer::CVoiceLump::GetFreeChannel()
{
	for (int i = 0; i < m_Voices.Length(); i++)
		if (!m_Voices[i].IsEnabled())
			return i;

	return 0;
}

// ----------------------------------------------------------------
// Name:		TriggSound
// Description: None
// ----------------------------------------------------------------
CMixerVoice* ISoundServer::CVoiceLump::TriggSound(const CSound &Sound)
{
	int iChannel = Sound.m_Channel;

	if (iChannel == -1)
		iChannel = GetFreeChannel();

	m_Voices[iChannel].SetData(			Sound.m_pData[0], Sound.m_pData[1], Sound.m_DataLength);
	m_Voices[iChannel].SetPlayMode(		Sound.m_PlayMode);
	m_Voices[iChannel].SetLoopStart(	Sound.m_LoopStart);
	m_Voices[iChannel].SetLoopEnd(		Sound.m_LoopEnd);
	m_Voices[iChannel].SetFrequency(	Sound.m_Frequency);
	m_Voices[iChannel].SetVolume(		Sound.m_Volume);
	m_Voices[iChannel].SetPan(			Sound.m_Pan);
	m_Voices[iChannel].ResetPosition();

	return &m_Voices[iChannel];
}

// ----------------------------------------------------------------
// Name:		GetNumVoices
// Description: None
// ----------------------------------------------------------------
int CSoundServer_PortAudio::GetNumVoices() const
{
	int n = 0;

	for (int i = 0; i < m_VoiceLumps.Length(); i++)
		for (int j = 0; j < m_VoiceLumps[i]->m_Voices.Length(); j++)
		if (m_VoiceLumps[i]->m_Voices[j].IsEnabled())
			n++;

	return n;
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
