// ----------------------------------------------------------------
// File: audiokit_portaudio.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#ifdef AUDIO_USE_PORTAUDIO

#include <framework/audio/portaudio/portaudio.h>

#include <framework/base/log.h>
#include "module/module.h"
#include "mixer/mixer.h"
#include "mixer/mixereffect.h"
#include "audiokit.h"

using namespace NFramework;

//
// Audio Kit using PortAudio
//
class CAudioKit_PortAudio : public CAudioKit
{
public:
	CAudioKit_PortAudio();
	~CAudioKit_PortAudio();

	bool				Initialize(int, int, int);
	bool				Finalize();

	int					GetNumVoices() const;
	fp32				GetCPULoad() const;

	void				InitMixer();

	PortAudioStream*	m_pStream;
};
MACRO_REGISTER_CLASS(CAudioKit_PortAudio, "framework/audiokit");

int16 *pOutput;

// ----------------------------------------------------------------
// Name:		Callback
// Description: Heart
// ----------------------------------------------------------------
static int Callback(void *pInputBuffer, void *pOutputBuffer, uint32 Samples, PaTimestamp OutTime, void *pUserData)
{
	CAudioKit::GetInstance().MixerCallback((int16 *)pOutputBuffer, Samples);

	pOutput = (int16 *)pOutputBuffer;

    return 0;
}

// ----------------------------------------------------------------
// Name:		None
// Description: None
// ----------------------------------------------------------------
CAudioKit_PortAudio::CAudioKit_PortAudio()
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
CAudioKit_PortAudio::~CAudioKit_PortAudio()
{
	Finalize();
}

// ----------------------------------------------------------------
// Name:		InitMixer
// Description: None
// ----------------------------------------------------------------
void CAudioKit_PortAudio::InitMixer()
{
	m_MixBuffer.SetLength(m_Format.m_BufferSize, 0);

	m_Mixer.Init(m_Format.m_SampleRate, m_Format.m_Channels);
	m_MixVolume = 2;
}

// ----------------------------------------------------------------
// Name:		Initialize
// Description: None
// ----------------------------------------------------------------
bool CAudioKit_PortAudio::Initialize(int SampleRate, int Channels, int BufferLengthMSec)
{
	const int BufferSize = 128;

	if (m_Started)
	{
		CLog::Write("Audio Kit already started. Halting...\n");
		Finalize();
	}

	CLog::Write("Starting Audio Kit\n");
	CLog::Write("  Initializing [PortAudio]...\n");

	//
	int NumBuffers = Max( (BufferLengthMSec * SampleRate + (BufferSize-1)*1000) / (1000 * BufferSize), 2);
	int MinNumBuffers = Pa_GetMinNumBuffers(SampleRate, BufferSize);

	if (NumBuffers < MinNumBuffers)
	{
		CLog::Write("  WARNING: Requested latency to low - Fixed");
		NumBuffers = MinNumBuffers;
	}

	if (Channels == 1 || Channels == 2)
		m_Format.m_Channels = Channels;
	else
		return false;

	m_Format.m_SampleRate = SampleRate;
	m_Format.m_BufferSize = BufferSize * m_Format.m_Channels;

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
				m_Format.m_Channels,
				paInt16,
				m_Format.m_SampleRate,
				BufferSize,
				NumBuffers,
				Callback,
				0x0);

	if (Status != paNoError)
	{
		CLog::Write("  Failed: \"%s\"\n", Pa_GetErrorText(Status));
		return false;
	}

	CLog::Write("  Sample Rate: %i Hz, Format: 16-bit %s, Latency: %i msec\n", SampleRate, Channels == 1 ? "Mono" : "Stereo", 1000 * NumBuffers * BufferSize / SampleRate);

	// Initialize Mixer
	InitMixer();

	Pa_StartStream(m_pStream);
	m_Started = true;

	return true;
}

// ----------------------------------------------------------------
// Name:		Finalize
// Description: None
// ----------------------------------------------------------------
bool CAudioKit_PortAudio::Finalize()
{
	if (m_Started == false)
		return false;

	m_pModule = 0x0;
	m_Started = false;

	Pa_StopStream(m_pStream);
	Pa_CloseStream(m_pStream);
	Pa_Terminate();

	m_MixerChunks.DeleteAndClear();
	m_MixBuffer.Clear();

	return true;
}

// ----------------------------------------------------------------
// Name:		GetCPULoad
// Description: None
// ----------------------------------------------------------------
fp32 CAudioKit_PortAudio::GetCPULoad() const
{
	return fp32(100 * Pa_GetCPULoad(m_pStream));
}

#endif
