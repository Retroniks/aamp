// ----------------------------------------------------------------
// File: soundserver.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <foo/base/memory.h>
#include <framework/base/log.h>
#include <framework/math/math.h>
#include <framework/sound/portaudio/portaudio.h>
#include "softmixer/mixer.h"
#include "module/module.h"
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

	bool							Start(int, int);
	bool							Halt();
	CMixerChannel*					AllocateExtendedChannels(int);

	void							PlayModule(IMusicModule *);
	CMixerChannel*					TriggSound(const CSoundSource &);

	void							SetMixerVolume(uint8 _MixerVolume)										{ m_MixerVolume = _MixerVolume; }
	fp32							MixerVolume()													const	{ return m_MixerVolume; }
	int								ActiveChannels()												const;

	void							MixerCallback(int16 *, uint32);

	//
	void							InitMixer();
	int								GetFreeChannel();

	CMixer							m_Mixer;
	TStaticVector<int32>			m_MixBuffer;
	uint8							m_MixerVolume;
	IMusicModule*					m_pModule;

	TStaticVector<CMixerChannel>	m_Channels;
	TStaticVector<CMixerChannel>	m_ExtendedChannels;

	PortAudioStream*				m_pStream;
};
MACRO_REGISTER_CLASS(CSoundServer_PortAudio, "framework/soundserver");

CSoundServer_PortAudio *g_pSoundServer = 0x0;
ISoundServer* ISoundServer::ms_pInstance = 0x0;

// ----------------------------------------------------------------
// Name:		None
// Description: None
// ----------------------------------------------------------------
CSoundSource::CSoundSource()
{
	m_PlayMode = ISoundServer::EPlayMode_Normal;
	m_LoopStart = 0;
	m_LoopEnd = 0;
	m_Channel = -1;
	m_Volume = 128;
	m_Pan = 0;
	m_Stereo = false;

	m_pData[0] = 0x0;
	m_pData[1] = 0x0;
}

//int16 *pOutput = 0;

// ----------------------------------------------------------------
// Name:		Callback
// Description: Heart
// ----------------------------------------------------------------
static int Callback(void *_pInputBuffer, void *_pOutputBuffer, uint32 _Samples, PaTimestamp _OutTime, void *_pUserData )
{
	g_pSoundServer->MixerCallback((int16 *)_pOutputBuffer, _Samples);

//	pOutput = (int16 *)_pOutputBuffer; 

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
	CLog::Write("  Initializing Software Mixer...\n");

	m_MixBuffer.SetLength(m_SoundFormat.m_BufferSize);

	m_Mixer.Init(m_SoundFormat.m_SampleRate, m_SoundFormat.m_Channels);
	m_MixerVolume = 2;
}

// ----------------------------------------------------------------
// Name:		Start
// Description: None
// ----------------------------------------------------------------
bool CSoundServer_PortAudio::Start(int _Format, int _NumChannels)
{
	if (m_Started)
	{
		CLog::Write("Sound Server already started. Halting...\n");
		Halt();
	}

	CLog::Write("Starting Sound Server\n");
	CLog::Write("  Initializing...\n");

	int Status = Pa_Initialize();

	if (Status != paNoError)
	{
		CLog::Write("  Failed: \"%s\"\n", Pa_GetErrorText(Status));
		return false;
	}

	// Create Stream
	if (_Format & ESampleRate_11025)
		m_SoundFormat.m_SampleRate = 11025;
	else if (_Format & ESampleRate_22050)
		m_SoundFormat.m_SampleRate = 22050;
	else if (_Format & ESampleRate_44100)
		m_SoundFormat.m_SampleRate = 44100;
	else
		return false;

	if (_Format & EChannels_1)
		m_SoundFormat.m_Channels = 1;
	else if (_Format & EChannels_2)
		m_SoundFormat.m_Channels = 2;
	else
		return false;

	int BufferSize = 128 * m_SoundFormat.m_SampleRate / 44100;
	m_SoundFormat.m_BufferSize = BufferSize * m_SoundFormat.m_Channels;

	Status = Pa_OpenDefaultStream(
				&m_pStream,
				0,
				m_SoundFormat.m_Channels,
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

	InitMixer();

	m_Channels.SetLength(_NumChannels);
	m_Started = true;

	Pa_StartStream(m_pStream);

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

	Pa_StopStream(m_pStream);
	Pa_CloseStream(m_pStream);
	Pa_Terminate();

	m_MixBuffer.Clear();
	m_Started = false;

	return true;
}

// ----------------------------------------------------------------
// Name:		AllocateExtendedChannels
// Description: None
// ----------------------------------------------------------------
CMixerChannel* CSoundServer_PortAudio::AllocateExtendedChannels(int _Num)
{
	m_ExtendedChannels.SetLength(_Num);

	return m_ExtendedChannels.LinearAddress();
}

// ----------------------------------------------------------------
// Name:		PlayModule
// Description: None
// ----------------------------------------------------------------
void CSoundServer_PortAudio::PlayModule(IMusicModule *_pModule)
{
	if (_pModule && _pModule->IsReady())
	{
		m_pModule = _pModule;
		m_pModule->Start();
	}
}

// ----------------------------------------------------------------
// Name:		TriggSound
// Description: None
// ----------------------------------------------------------------
CMixerChannel* CSoundServer_PortAudio::TriggSound(const CSoundSource &_SoundSource)
{
	int iChannel = _SoundSource.m_Channel;

	if (iChannel == -1)
		iChannel = GetFreeChannel();

	m_Channels[iChannel].SetData(_SoundSource.m_pData[0], _SoundSource.m_pData[1], _SoundSource.m_DataLength);
	m_Channels[iChannel].SetPlayMode(_SoundSource.m_PlayMode);
	m_Channels[iChannel].SetLoopStart(_SoundSource.m_LoopStart);
	m_Channels[iChannel].SetLoopEnd(_SoundSource.m_LoopEnd);
	m_Channels[iChannel].SetFrequency(_SoundSource.m_Frequency);
	m_Channels[iChannel].SetVolume(_SoundSource.m_Volume);
	m_Channels[iChannel].SetPan(_SoundSource.m_Pan);
	m_Channels[iChannel].SetStereo(_SoundSource.m_Stereo);
	m_Channels[iChannel].ResetPosition();

	return &m_Channels[iChannel];
}

// ----------------------------------------------------------------
// Name:		ActiveChannels
// Description: None
// ----------------------------------------------------------------
int CSoundServer_PortAudio::ActiveChannels() const
{
	int n = 0;

	for (int i = 0; i < m_Channels.Length(); i++)
		if (m_Channels[i].IsEnabled())
			n++;

	for (int i = 0; i < m_ExtendedChannels.Length(); i++)
		if (m_ExtendedChannels[i].IsEnabled())
			n++;

	return n;
}

// ----------------------------------------------------------------
// Name:		GetFreeChannel
// Description: None
// ----------------------------------------------------------------
int CSoundServer_PortAudio::GetFreeChannel()
{
	for (int i = 0; i < m_Channels.Length(); i++)
		if (!m_Channels[i].IsEnabled())
			return i;

	return 0;
}

// ----------------------------------------------------------------
// Name:		MixerCallback
// Description: None
// ----------------------------------------------------------------
void CSoundServer_PortAudio::MixerCallback(int16 *_pOutput, uint32 _Samples)
{
	static int SampleCounter;

	// Module player
	if (m_pModule && m_pModule->IsPlaying())
	{
		SampleCounter += _Samples;

		int Threshold = m_SoundFormat.m_SampleRate / g_pSoundServer->m_pModule->TickFreq();

		if (SampleCounter >= Threshold)
		{
			SampleCounter -= Threshold;
			m_pModule->Player();
		}
	}

	int32 *pMixBuffer = m_MixBuffer.LinearAddress();

	NFoo::MemorySet(pMixBuffer, 0, sizeof(*pMixBuffer) * m_SoundFormat.m_BufferSize);
	MACRO_CALL_MEMBER(m_Mixer, Mix)(pMixBuffer, m_SoundFormat.m_BufferSize, m_Channels.LinearAddress(), m_Channels.Length());

	// Mix Extended Channels
	if (m_ExtendedChannels.Length() > 0)
		MACRO_CALL_MEMBER(m_Mixer, Mix)(pMixBuffer, m_SoundFormat.m_BufferSize, m_ExtendedChannels.LinearAddress(), m_ExtendedChannels.Length());

	for (int i = 0; i < m_SoundFormat.m_BufferSize; i++)
		*_pOutput++ = int16(Clamp(*pMixBuffer++ >> m_MixerVolume, -32768, 32767));
}
