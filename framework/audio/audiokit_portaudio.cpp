// ----------------------------------------------------------------
// File: audiokit_portaudio.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#ifdef AUDIO_USE_PORTAUDIO

#include <framework/external/portaudio/portaudio.h>

#include <framework/base/log.h>
#include <framework/base/basicfunctors.h>
#include "mixer/mixer.h"
#include "mixer/mixereffect.h"
#include "internal.h"
#include "audiokit.h"

using namespace NFramework;
using namespace NAudioKit;

namespace
{
	CInternalMixer g_Mixer;
	PaStream* g_pStream;
}

// ----------------------------------------------------------------
// Name:		AudioCallback
// Description: Heart
// ----------------------------------------------------------------
static int AudioCallback(const void *pInputBuffer, void *pOutputBuffer, unsigned long Frames, const PaStreamCallbackTimeInfo* pTimeInfo, PaStreamCallbackFlags Status, void *pData)
{
	NAudioKit::MixerCallback(&g_Mixer, g_pMusicPlayer, (int16 *)pOutputBuffer, Frames);

    return 0;
}

// ----------------------------------------------------------------
// Name:		StartStream
// Description: None
// ----------------------------------------------------------------
bool NAudioKit::StartStream(int SampleRate, int NumChannels)
{
	g_pMusicPlayer = 0x0;
#ifdef ENABLE_DSP_EFFECTS
	g_pGlobalPostEffect = 0x0;
#endif

	CLog::Write("Initializing Audio Kit... ");

	if (NumChannels != 1 && NumChannels != 2)
		return false;

	g_StreamFormat.m_SampleRate = SampleRate;
	g_StreamFormat.m_NumChannels = NumChannels;

	// Initialize Portaudio
	int Status = Pa_Initialize();

	if (Status != paNoError)
	{
		CLog::Write("  Failed: \"%s\"\n", Pa_GetErrorText(Status));
		return false;
	}

	// Open Stream
	PaStreamParameters StreamParams;
	
	StreamParams.device = Pa_GetDefaultOutputDevice();
	StreamParams.channelCount = NumChannels;
	StreamParams.sampleFormat = paInt16;
	StreamParams.suggestedLatency = 100.0 / 1000.0;
	StreamParams.hostApiSpecificStreamInfo = 0x0;
	
//	Status = Pa_OpenDefaultStream(&g_pStream, 0, g_StreamFormat.m_NumChannels, paInt16, SampleRate, 0, AudioCallback, 0x0);
	Status = Pa_OpenStream(&g_pStream, 0, &StreamParams, SampleRate, 0, 0, AudioCallback, 0x0);

	if (Status != paNoError)
	{
		CLog::Write("  Failed: \"%s\"\n", Pa_GetErrorText(Status));
		return false;
	}

	const PaHostApiInfo *pHostAPI = Pa_GetHostApiInfo( Pa_GetDefaultHostApi() );
	const PaStreamInfo* pStreamInfo = Pa_GetStreamInfo(g_pStream);
	const PaDeviceInfo* pDeviceInfo = Pa_GetDeviceInfo( Pa_GetDefaultOutputDevice() );

	CLog::Write("OK\n");
	CLog::Write("  %s (%s), %i Hz, 16-bit %s, %i ms latency\n", pHostAPI->name, pDeviceInfo->name, SampleRate, NumChannels == 1 ? "Mono" : "Stereo", int(1000*pStreamInfo->outputLatency));

#ifdef CONF_DEBUG
	CLog::Write("  Devices: ");

	for (int i = 0; i < Pa_GetDeviceCount(); i++)
	{
		const PaDeviceInfo* pDeviceInfo = Pa_GetDeviceInfo(i);
		CLog::Write("%s, ", pDeviceInfo->name);
	}

	CLog::Write("\n");
#endif

	// Initialize Mixer
	g_Mixer.Initialize(g_StreamFormat.m_SampleRate, g_StreamFormat.m_NumChannels);
	g_MixVolume = 2;

	// Start stream
	Pa_StartStream(g_pStream);

	return true;
}

// ----------------------------------------------------------------
// Name:		StopStream
// Description: None
// ----------------------------------------------------------------
bool NAudioKit::StopStream()
{
	Pa_StopStream(g_pStream);
	Pa_CloseStream(g_pStream);
	Pa_Terminate();

	g_Mixers.ApplyFunctor(TDeleteFunctor<CMixer*>::Get());
	g_Mixers.Clear();

	g_MixBuffer.Clear();
	g_pMusicPlayer = 0x0;

	return true;
}

#endif
