// ----------------------------------------------------------------
// File: audiokit_portaudio.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#ifdef AUDIO_USE_PORTAUDIO

#include <framework/base/log.h>
#include <framework/base/fixedarray.h>
#include <framework/base/basicfunctors.h>
#include <framework/external/portaudio/portaudio.h>
#include "mixer/mixer.h"
#include "mixer/mixereffect.h"
#include "internal.h"
#include "audiokit.h"

using namespace NFramework;
using namespace NAudioKit;

namespace NFramework { namespace NAudioKit
{
	struct SAudioDeviceImplData
	{
		PaStream* 			m_pStream;		// PortAudio stream
		CVoiceMixer 		m_VoiceMixer;	// Software mixer
		TFixedArray<int32> 	m_MixBuffer;	// Mixer output buffer
	};
} }

// ----------------------------------------------------------------
// Name:		AudioCallback
// Description: Heart
// ----------------------------------------------------------------
static int AudioCallback(const void *pInputBuffer, void *pOutputBuffer, unsigned long Frames, const PaStreamCallbackTimeInfo* pTimeInfo, PaStreamCallbackFlags Status, void *pData)
{
	//NAudioKit::MixerCallback(&g_Mixer, m_pMusicCallback, (int16 *)pOutputBuffer, Frames);

    return 0;
}




// ----------------------------------------------------------------
// Name:		CAudioDevice
// Description: None
// ----------------------------------------------------------------
CAudioDevice::CAudioDevice()
{
	m_pImplData = new SAudioDeviceImplData;
}

// ----------------------------------------------------------------
// Name:		~CAudioDevice
// Description: None
// ----------------------------------------------------------------
CAudioDevice::~CAudioDevice()
{
	delete m_pImplData;
}

// ----------------------------------------------------------------
// Name:		StartStream
// Description: None
// ----------------------------------------------------------------
bool CAudioDevice::StartStream(EFormat Format, int SampleRate)
{
	FW_ASSERT_MSG(Format == FMT_MONO || Format == FMT_STEREO, "Only mono and stereo formats are supported.");

	const int32 FramesPerBuffer = 128;

	m_pMusicCallback = 0x0;
#ifdef MIXER_DSP_EFFECTS
//	g_pGlobalPostEffect = 0x0;
#endif

	CLog::Write("Initializing audio device: ");

	m_Format = Format;
	m_SampleRate = SampleRate;

	// Initialize Portaudio
	int Status = Pa_Initialize();

	if (Status != paNoError)
	{
		CLog::Write("Failed: \"%s\"\n", Pa_GetErrorText(Status));
		return false;
	}

	// Open Stream
	PaStreamParameters StreamParams;

	StreamParams.device = Pa_GetDefaultOutputDevice();
	StreamParams.channelCount = (int)Format;
	StreamParams.sampleFormat = paInt16;
	StreamParams.suggestedLatency = 100.0 / 1000.0;
	StreamParams.hostApiSpecificStreamInfo = 0x0;

//	Status = Pa_OpenDefaultStream(&m_pImplData->m_pStream, 0, m_StreamFormat.m_NumChannels, paInt16, SampleRate, 0, AudioCallback, 0x0);
	Status = Pa_OpenStream(&m_pImplData->m_pStream, 0, &StreamParams, SampleRate, FramesPerBuffer, 0, AudioCallback, 0x0);

	if (Status != paNoError)
	{
		CLog::Write("  Failed: \"%s\"\n", Pa_GetErrorText(Status));
		return false;
	}

	const PaHostApiInfo *pHostAPI = Pa_GetHostApiInfo( Pa_GetDefaultHostApi() );
	const PaStreamInfo* pStreamInfo = Pa_GetStreamInfo(m_pImplData->m_pStream);
	const PaDeviceInfo* pDeviceInfo = Pa_GetDeviceInfo( Pa_GetDefaultOutputDevice() );

	CLog::Write("%s (%s), %i Hz, 16-bit %s, %i ms latency\n", pHostAPI->name, pDeviceInfo->name, SampleRate, Format == FMT_MONO ? "Mono" : "Stereo", int(1000*pStreamInfo->outputLatency));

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
	m_pImplData->m_VoiceMixer.Initialize(m_SampleRate, m_Format);
	m_pImplData->m_MixBuffer.SetSize(FramesPerBuffer);
	m_OutputBitShift = 2;

	// Start stream
	Pa_StartStream(m_pImplData->m_pStream);

	return true;
}

// ----------------------------------------------------------------
// Name:		StopStream
// Description: None
// ----------------------------------------------------------------
bool CAudioDevice::StopStream()
{
	Pa_StopStream(m_pImplData->m_pStream);
	Pa_CloseStream(m_pImplData->m_pStream);
	Pa_Terminate();

	m_Mixers.ApplyFunctor(TDeleteFunctor<CMixer*>::Get());
	m_Mixers.Clear();

	m_pMusicCallback = 0x0;

	return true;
}

#endif
