// ----------------------------------------------------------------
// File: audiokit_rtaudio.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#ifdef AUDIO_USE_RTAUDIO

#include <framework/audio/rtaudio/RtAudio.h>

#include <foo/base/sys.h>
#include <framework/base/log.h>
#include "module/module.h"
#include "mixer/mixer.h"
#include "mixer/mixereffect.h"
#include "audiokit.h"

using namespace NFramework;

//
// Audio Kit using RtAudio
//
class CAudioKit_RtAudio : public CAudioKit
{
public:
	CAudioKit_RtAudio();
	~CAudioKit_RtAudio();

	bool		Initialize(int, int, int);
	bool		Finalize();

	int			GetNumVoices() const;
	fp32		GetCPULoad() const;

	void		InitMixer();

	RtAudio*	m_pAudio;
};
MACRO_REGISTER_CLASS(CAudioKit_RtAudio, "framework/audiokit");

int16 *pOutput;

// ----------------------------------------------------------------
// Name:		Callback
// Description: Heart
// ----------------------------------------------------------------
static int Callback(char *pOutputBuffer, int Samples, void *)
{
	CAudioKit::GetInstance().MixerCallback((int16 *)pOutputBuffer, Samples);

	pOutput = (int16 *)pOutputBuffer;

    return 0;
}

// ----------------------------------------------------------------
// Name:		None
// Description: None
// ----------------------------------------------------------------
CAudioKit_RtAudio::CAudioKit_RtAudio()
{
	m_pAudio = 0x0;
	m_pModule = 0x0;

#ifdef ENABLE_DSP_EFFECTS
	m_pEffect = 0x0;

#endif
}

// ----------------------------------------------------------------
// Name:		None
// Description: None
// ----------------------------------------------------------------
CAudioKit_RtAudio::~CAudioKit_RtAudio()
{
	Finalize();
}

// ----------------------------------------------------------------
// Name:		InitMixer
// Description: None
// ----------------------------------------------------------------
void CAudioKit_RtAudio::InitMixer()
{
	m_MixBuffer.SetLength(m_Format.m_BufferSize, 0);

	m_Mixer.Init(m_Format.m_SampleRate, m_Format.m_Channels);
	m_MixVolume = 2;
}

// ----------------------------------------------------------------
// Name:		Initialize
// Description: None
// ----------------------------------------------------------------
bool CAudioKit_RtAudio::Initialize(int SampleRate, int Channels, int BufferLengthMSec)
{
	if (m_Started)
	{
		CLog::Write("Audio Kit already started. Halting...\n");
		Finalize();
	}

	CLog::Write("Starting Audio Kit\n");
	CLog::Write("  Initializing [RTAudio]...\n");

	m_Format.m_SampleRate = SampleRate;

	if (Channels == 1 || Channels == 2)
		m_Format.m_Channels = Channels;
	else
		return false;

	// Initialize RtAudio
	int BufferSize = 128;
	int NumBuffers = Max( (BufferLengthMSec * SampleRate + (BufferSize-1)*1000) / (1000 * BufferSize), 2);

	try
	{
		m_pAudio = new RtAudio(0, m_Format.m_Channels, 0, 0, RTAUDIO_SINT16, SampleRate, &BufferSize, &NumBuffers);
	}
	catch (...)
	{
		SafeDelete(m_pAudio);
		CLog::Write("  Failed: \n");
		return false;
	}

	m_Format.m_BufferSize = BufferSize * m_Format.m_Channels;

	// Open Stream
	try
	{
		m_pAudio->setStreamCallback(&Callback, 0x0);
	}
	catch (...)
	{
		SafeDelete(m_pAudio);
		CLog::Write("  Failed: \n");
		return false;
	}

	CLog::Write("  Sample Rate: %i Hz, Format: 16-bit %s, Latency: %i msec\n", SampleRate, Channels == 1 ? "Mono" : "Stereo", 1000 * NumBuffers * BufferSize / SampleRate);

	// Initialize Mixer
	InitMixer();

	m_pAudio->startStream();
	m_Started = true;

	return true;
}

// ----------------------------------------------------------------
// Name:		Finalize
// Description: None
// ----------------------------------------------------------------
bool CAudioKit_RtAudio::Finalize()
{
	if (m_Started == false)
		return false;

	m_pModule = 0x0;
	m_Started = false;

	m_pAudio->closeStream();
	SafeDelete(m_pAudio);

	m_MixerChunks.DeleteAndClear();
	m_MixBuffer.Clear();

	return true;
}

// ----------------------------------------------------------------
// Name:		GetCPULoad
// Description: None
// ----------------------------------------------------------------
fp32 CAudioKit_RtAudio::GetCPULoad() const
{
	return -1;
}

#endif
