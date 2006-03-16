// ----------------------------------------------------------------
// File: audioserver_rtaudio.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <framework/sound/rtaudio/RtAudio.h>

#include <foo/base/sys.h>
#include <framework/base/log.h>
#include "module/module.h"
#include "mixer/mixer.h"
#include "mixer/mixereffect.h"
#include "audioserver.h"

using namespace NFramework;

//
// Sound Server using RtAudio
//
class CAudioServer_RtAudio : public CAudioServer
{
public:
	CAudioServer_RtAudio();
	~CAudioServer_RtAudio();

	bool					Start(int, int, int);
	bool					Halt();

	int						GetNumVoices() const;
	fp32					GetCPULoad() const;

	void					InitMixer();

	RtAudio*				m_pAudio;
};
//MACRO_REGISTER_CLASS(CAudioServer_RtAudio, "framework/audioserver");

// ----------------------------------------------------------------
// Name:		Callback
// Description: Heart
// ----------------------------------------------------------------
static int Callback(char *pOutputBuffer, int Samples, void *)
{
	CAudioServer::GetInstance().MixerCallback((int16 *)pOutputBuffer, Samples);

    return 0;
}

// ----------------------------------------------------------------
// Name:		None
// Description: None
// ----------------------------------------------------------------
CAudioServer_RtAudio::CAudioServer_RtAudio()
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
CAudioServer_RtAudio::~CAudioServer_RtAudio()
{
	Halt();
}

// ----------------------------------------------------------------
// Name:		InitMixer
// Description: None
// ----------------------------------------------------------------
void CAudioServer_RtAudio::InitMixer()
{
	m_MixBuffer.SetLength(m_SoundFormat.m_BufferSize, 0);

	m_Mixer.Init(m_SoundFormat.m_SampleRate, m_SoundFormat.m_FormatChannels);
	m_MixerVolume = 2;
}

// ----------------------------------------------------------------
// Name:		Start
// Description: None
// ----------------------------------------------------------------
bool CAudioServer_RtAudio::Start(int SampleRate, int FormatChannels, int BufferSize)
{
	if (m_Started)
	{
		CLog::Write("Sound Server already started. Halting...\n");
		Halt();
	}

	CLog::Write("Starting Sound Server\n");
	CLog::Write("  Initializing...\n");

	m_SoundFormat.m_SampleRate = SampleRate;

	if (FormatChannels == 1)
		m_SoundFormat.m_FormatChannels = 1;
	else if (FormatChannels == 2)
		m_SoundFormat.m_FormatChannels = 2;
	else
		return false;

	int RealBufferSize = BufferSize;

	// Initialize RtAudio
	try
	{
		m_pAudio = new RtAudio(0, m_SoundFormat.m_FormatChannels, 0, 0, RTAUDIO_SINT16, SampleRate, &RealBufferSize, 16);
	}
	catch (...)
	{
		SafeDelete(m_pAudio);
		CLog::Write("  Failed: \n");
		return false;
	}

	m_SoundFormat.m_BufferSize = RealBufferSize * m_SoundFormat.m_FormatChannels;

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

	CLog::Write("  Sample Rate: %i Hz, Format: 16-bit %s, Buffer Size: %i samples\n", SampleRate, FormatChannels == 1 ? "Mono" : "Stereo", RealBufferSize);

	// Initialize Mixer
	InitMixer();

	m_pAudio->startStream();
	m_Started = true;

	return true;
}

// ----------------------------------------------------------------
// Name:		Halt
// Description: None
// ----------------------------------------------------------------
bool CAudioServer_RtAudio::Halt()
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
fp32 CAudioServer_RtAudio::GetCPULoad() const
{
	return -1;
}

