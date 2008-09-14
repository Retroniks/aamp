// ----------------------------------------------------------------
// File: audiokit_rtaudio.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#ifdef AUDIO_USE_RTAUDIO

#include <framework/external/RtAudio/RtAudio.h>

#include <framework/base/log.h>
#include "mixer/mixer.h"
#include "mixer/mixereffect.h"
#include "internal.h"
#include "audiokit.h"

using namespace NFramework;
using namespace NAudioKit;

namespace
{
	RtAudio			g_RtAudio;
	CInternalMixer			g_Mixer;
}

// ----------------------------------------------------------------
// Name:		AudioCallback
// Description: Heart
// ----------------------------------------------------------------
static int AudioCallback(void *pOutputBuffer, void *pInputBuffer, uint Frames, double StreamTime, RtAudioStreamStatus Status, void *pData)
{
	NAudioKit::MixerCallback(&g_Mixer, m_pModule, (int16*)pOutputBuffer, Frames);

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

	if (NumChannels == 1 || NumChannels == 2)
		g_StreamFormat.m_NumChannels = Channels;
	else
		return false;

	// Open Stream
	g_StreamFormat.m_SampleRate = SampleRate;
	uint Frames = 256;

	try
	{
		RtAudio::StreamParameters Params;
		Params.deviceId = g_RtAudio.getDefaultOutputDevice();
		Params.nChannels = Channels;
		Params.firstChannel = 0;

		g_RtAudio.openStream(&Params, 0x0, RTAUDIO_SINT16, SampleRate, &Frames, &AudioCallback, 0x0);

		CLog::Write("OK\n");
		CLog::Write("  %i Hz, 16-bit %s, %i ms latency\n", SampleRate, Channels == 1 ? "Mono" : "Stereo", 1000 * Frames / SampleRate);
	}
	catch (...)
	{
		CLog::Write("Failed\n");
		return false;
	}

	// Initialize Mixer
	g_Mixer.Initialize(g_StreamFormat.m_SampleRate, g_StreamFormat.m_NumChannels);
	g_MixVolume = 2;

	// Start stream
	g_RtAudio.startStream();

	return true;
}

// ----------------------------------------------------------------
// Name:		Finalize
// Description: None
// ----------------------------------------------------------------
bool NAudioKit::Finalize()
{
	g_RtAudio.closeStream();
	m_MixBuffer.Clear();
	m_Mixers.DeleteAndClear();

	return true;
}

#endif
