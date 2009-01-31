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
#include "audiodevice.h"

using namespace NFramework;
using namespace NAudioKit;

namespace NFramework { namespace NAudioKit
{
	struct SAudioDeviceImplData
	{
		PaStream* 			m_pStream;		// PortAudio stream
	};
} }

// ----------------------------------------------------------------
// Name:		AudioCallback
// Description: Heart
// ----------------------------------------------------------------
static int AudioCallback(const void *pInputBuffer, void *pOutputBuffer, unsigned long Frames, const PaStreamCallbackTimeInfo* pTimeInfo, PaStreamCallbackFlags Status, void *pData)
{
	NAudioKit::MixerCallback((CAudioDevice*)pData, (int16 *)pOutputBuffer, Frames);
    return 0;
}




// ----------------------------------------------------------------
// Name:		CAudioDevice
// Description: None
// ----------------------------------------------------------------
CAudioDevice::CAudioDevice()
{
	m_Format = FMT_INVALID;
	m_SampleRate = 0;
	m_MixVolumeReduction = 0;
	m_pImplData = new SAudioDeviceImplData;
}

// ----------------------------------------------------------------
// Name:		~CAudioDevice
// Description: None
// ----------------------------------------------------------------
CAudioDevice::~CAudioDevice()
{
	SafeDelete(m_pImplData);

	m_Mixers.ApplyFunctor(TDeleteFunctor<CMixerBoard*>::Get());
	m_Mixers.Clear();
}

// ----------------------------------------------------------------
// Name:		StartStream
// Description: None
// ----------------------------------------------------------------
bool CAudioDevice::StartStream(EFormat Format, int SampleRate)
{
	FW_ASSERT_MSG(Format == FMT_MONO || Format == FMT_STEREO, "Only mono and stereo formats are supported.");

	CLog::Write("Initializing audio device: ");

	m_Format = Format;
	m_SampleRate = SampleRate;
	m_pMusicCallback = 0x0;

#ifdef MIXER_DSP_EFFECTS
//	g_pGlobalPostEffect = 0x0;
#endif

	// Initialize Portaudio
	int Status = Pa_Initialize();

	if (Status != paNoError)
	{
		CLog::Write("Failed: \"%s\"\n", Pa_GetErrorText(Status));
		return false;
	}

	// Open Stream
	PaStreamParameters StreamParams;

	const int32 NumFrames = 128;
	const int32 NumSamples = NumFrames * GetNumberOfChannels();

	StreamParams.device = Pa_GetDefaultOutputDevice();
	StreamParams.channelCount = GetNumberOfChannels();
	StreamParams.sampleFormat = paInt16;
	StreamParams.suggestedLatency = 100.0 / 1000.0;
	StreamParams.hostApiSpecificStreamInfo = 0x0;

	Status = Pa_OpenStream(&m_pImplData->m_pStream, 0, &StreamParams, SampleRate, NumFrames, 0, AudioCallback, this);

	if (Status != paNoError)
	{
		CLog::Write("  Failed: \"%s\"\n", Pa_GetErrorText(Status));
		return false;
	}

	const PaHostApiInfo *pHostAPI = Pa_GetHostApiInfo( Pa_GetDefaultHostApi() );
	const PaStreamInfo* pStreamInfo = Pa_GetStreamInfo(m_pImplData->m_pStream);
	const PaDeviceInfo* pDeviceInfo = Pa_GetDeviceInfo( Pa_GetDefaultOutputDevice() );

	CLog::Write("%s (%s), %i Hz, 16-bit %s, %i ms latency\n", pHostAPI->name, pDeviceInfo->name, SampleRate, Format == FMT_MONO ? "Mono" : "Stereo", int(1000*pStreamInfo->outputLatency));

	// Initialize Mixer
	m_MixVolumeReduction = 2;
	CSoftwareMixer::Setup(this, NumSamples);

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

	m_pMusicCallback = 0x0;

	return true;
}

#endif
