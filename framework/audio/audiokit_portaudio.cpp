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

	bool		Initialize(int, int, int);
	void		InitializeMixer(int Frames);
	bool		Finalize();

	int			GetNumVoices() const;

	PaStream*	m_pStream;
};
MACRO_REGISTER_CLASS(CAudioKit_PortAudio, "framework/audiokit");

int16 *pOutput;

// ----------------------------------------------------------------
// Name:		Callback
// Description: Heart
// ----------------------------------------------------------------
static int Callback(const void *pInputBuffer, void *pOutputBuffer, uint32 Frames, const PaStreamCallbackTimeInfo*, PaStreamCallbackFlags, void *)
{
	CAudioKit::GetInstance().MixerCallback((int16 *)pOutputBuffer, Frames);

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
// Name:		InitializeMixer
// Description: None
// ----------------------------------------------------------------
void CAudioKit_PortAudio::InitializeMixer(int Frames)
{
	m_MixBuffer.SetLength(Frames, 0);

	m_Mixer.Initialize(m_Format.m_SampleRate, m_Format.m_NumChannels);
	m_MixVolume = 2;
}

// ----------------------------------------------------------------
// Name:		Initialize
// Description: None
// ----------------------------------------------------------------
bool CAudioKit_PortAudio::Initialize(int SampleRate, int NumChannels, int BufferLengthMSec)
{
	const int FramesPerBuffer = 128;

	if (m_Started)
	{
		CLog::Write("Audio Kit already started. Halting...\n");
		Finalize();
	}

	CLog::Write("Starting Audio Kit\n");
	CLog::Write("  Initializing...\n");

	if (NumChannels != 1 && NumChannels != 2)
		return false;

	m_Format.m_NumChannels = NumChannels;
	m_Format.m_SampleRate = SampleRate;

	// Initialize Portaudio
	int Status = Pa_Initialize();

	if (Status != paNoError)
	{
		CLog::Write("  Failed: \"%s\"\n", Pa_GetErrorText(Status));
		return false;
	}

	// Open Stream
	PaStreamParameters StreamInfo;

	Status = Pa_OpenDefaultStream(&m_pStream, 0, m_Format.m_NumChannels, paInt16, SampleRate, FramesPerBuffer, Callback, 0x0);

	if (Status != paNoError)
	{
		CLog::Write("  Failed: \"%s\"\n", Pa_GetErrorText(Status));
		return false;
	}

	const PaHostApiInfo *pHostAPI = Pa_GetHostApiInfo( Pa_GetDefaultHostApi() );
	const PaStreamInfo* pInfo = Pa_GetStreamInfo(m_pStream);

	CLog::Write("  Host API: %s\n", pHostAPI->name);
	CLog::Write("  Sample Rate: %i\n", SampleRate);
	CLog::Write("  Sample Format: 16-bit %s\n", NumChannels == 1 ? "Mono" : "Stereo");
	CLog::Write("  Latency: %i msec\n", int(1000*pInfo->outputLatency));

	InitializeMixer(FramesPerBuffer * NumChannels);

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

#endif
