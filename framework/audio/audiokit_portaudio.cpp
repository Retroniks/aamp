// ----------------------------------------------------------------
// File: audiokit_portaudio.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#ifdef AUDIO_USE_PORTAUDIO

#include <framework/external/portaudio/portaudio.h>

#include <framework/base/log.h>
#include "mixer/mixer.h"
#include "mixer/mixereffect.h"
#include "internal.h"
#include "audiokit.h"

using namespace NFramework;
using namespace NAudioKit;

namespace
{
	int16*			pOutput;
	PaStream*		m_pStream;
	CMixer			m_Mixer;
}

// ----------------------------------------------------------------
// Name:		AudioCallback
// Description: Heart
// ----------------------------------------------------------------
static int AudioCallback(const void *pInputBuffer, void *pOutputBuffer, unsigned long Frames, const PaStreamCallbackTimeInfo* pTimeInfo, PaStreamCallbackFlags Status, void *pData)
{
	NAudioKit::MixerCallback(&m_Mixer, m_pModule, (int16 *)pOutputBuffer, Frames);

	pOutput = (int16 *)pOutputBuffer;

    return 0;
}

// ----------------------------------------------------------------
// Name:		Initialize
// Description: None
// ----------------------------------------------------------------
bool NAudioKit::Initialize(int SampleRate, int NumChannels)
{
	m_pModule = 0x0;
#ifdef ENABLE_DSP_EFFECTS
	m_pEffect = 0x0;
#endif

	CLog::Write("Initializing Audio Kit... ");

	if (NumChannels != 1 && NumChannels != 2)
		return false;

	m_StreamFormat.m_SampleRate = SampleRate;
	m_StreamFormat.m_NumChannels = NumChannels;

	// Initialize Portaudio
	int Status = Pa_Initialize();

	if (Status != paNoError)
	{
		CLog::Write("  Failed: \"%s\"\n", Pa_GetErrorText(Status));
		return false;
	}

	// Open Stream
	Status = Pa_OpenDefaultStream(&m_pStream, 0, m_StreamFormat.m_NumChannels, paInt16, SampleRate, 0, AudioCallback, 0x0);

	if (Status != paNoError)
	{
		CLog::Write("  Failed: \"%s\"\n", Pa_GetErrorText(Status));
		return false;
	}

	const PaHostApiInfo *pHostAPI = Pa_GetHostApiInfo( Pa_GetDefaultHostApi() );
	const PaStreamInfo* pInfo = Pa_GetStreamInfo(m_pStream);

	CLog::Write("OK\n");
	CLog::Write("  %s, %i Hz, 16-bit %s, %i ms latency\n", pHostAPI->name, SampleRate, NumChannels == 1 ? "Mono" : "Stereo", int(1000*pInfo->outputLatency));

	// Initialize Mixer
	m_Mixer.Initialize(m_StreamFormat.m_SampleRate, m_StreamFormat.m_NumChannels);
	m_MixVolume = 2;

	// Start stream
	Pa_StartStream(m_pStream);

	return true;
}

// ----------------------------------------------------------------
// Name:		Finalize
// Description: None
// ----------------------------------------------------------------
bool NAudioKit::Finalize()
{
	m_pModule = 0x0;

	Pa_StopStream(m_pStream);
	Pa_CloseStream(m_pStream);
	Pa_Terminate();

	m_MixBuffer.Clear();
	m_MixerChunks.DeleteAndClear();

	return true;
}

#endif
