// ----------------------------------------------------------------
// File: soundserver_portaudio.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <framework/sound/portaudio/portaudio.h>

#include <framework/base/log.h>
#include "module/module.h"
#include "mixer/mixer.h"
#include "mixer/mixereffect.h"
#include "soundserver.h"

using namespace NFramework;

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

	PortAudioStream*		m_pStream;
};
//MACRO_REGISTER_CLASS(CSoundServer_PortAudio, "framework/soundserver");

// ----------------------------------------------------------------
// Name:		Callback
// Description: Heart
// ----------------------------------------------------------------
static int Callback(void *pInputBuffer, void *pOutputBuffer, uint32 Samples, PaTimestamp OutTime, void *pUserData)
{
	CSoundServer::GetInstance().MixerCallback((int16 *)pOutputBuffer, Samples);

    return 0;
}

// ----------------------------------------------------------------
// Name:		None
// Description: None
// ----------------------------------------------------------------
CSoundServer_PortAudio::CSoundServer_PortAudio()
{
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
	Status = Pa_OpenDefaultStream(
				&m_pStream,
				0,
				m_SoundFormat.m_FormatChannels,
				paInt16,
				m_SoundFormat.m_SampleRate,
				BufferSize,
				2,
				Callback,
				0x0);

	if (Status != paNoError)
	{
		CLog::Write("  Failed: \"%s\"\n", Pa_GetErrorText(Status));
		return false;
	}

	CLog::Write("  Sample Rate: %i Hz, Format: 16-bit %s, Buffer Size: %i samples\n", SampleRate, FormatChannels == 1 ? "Mono" : "Stereo", BufferSize);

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
