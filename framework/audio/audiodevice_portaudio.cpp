// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// File: audiokit_portaudio.cpp
//
// Copyright (C) Markus Buretorp
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#ifdef AUDIO_USE_PORTAUDIO

#include <sdk/portaudio/portaudio.h>
#include <framework/base/array.h>
#include "mixer/mixerdsp.h"
#include "mixer/mixer.h"
#include "audiodevice.h"

using namespace NFramework;

namespace NFramework
{
	struct SAD_ImplData
	{
		PaStream* m_pStream;	// PortAudio stream
	};
}

F_CLASS_REGISTER_EX(CAudioDevice_PortAudio, "AudioDevice.PortAudio");

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	PortAudioCallback
// Description: Heart
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
static int PortAudioCallback(const void *pInputBuffer, void *pOutputBuffer, unsigned long Frames, const PaStreamCallbackTimeInfo* pTimeInfo, PaStreamCallbackFlags Status, void *pData)
{
	MixerCallback((CAudioDevice*)pData, (int16 *)pOutputBuffer, Frames);
    return 0;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	CAudioDevice
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
CAudioDevice::CAudioDevice()
{
	m_Format = AD_FMT_INVALID;
	m_SampleRate = 0;
	m_MixVolumeReduction = 0;
	m_pImplData = FNew SAD_ImplData;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	~CAudioDevice
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
CAudioDevice::~CAudioDevice()
{
	Close();

	F_SAFEDELETE(m_pImplData);

	TDeleteFunction<CVoicePool> Function;
	m_Mixers.ApplyFunction(Function);
	m_Mixers.Clear();
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Open
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool CAudioDevice::Open(EAudioDeviceFormat Format, int SampleRate)
{
	F_ASSERT2(Format == AD_FMT_STEREO, "Only stereo format are supported.");

	F_TRACE("Initializing Audio Device: ");

	m_Format = Format;
	m_SampleRate = SampleRate;
	m_pMusicCallback = 0x0;

#ifdef MIXER_DSP
//	g_pGlobalPostEffect = 0x0;
#endif

	// Initialize Portaudio
	int Status = Pa_Initialize();

	if (Status != paNoError)
	{
		F_TRACE("Failed: \"%s\"\n", Pa_GetErrorText(Status));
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

	Status = Pa_OpenStream(&m_pImplData->m_pStream, 0, &StreamParams, SampleRate, NumFrames, 0, PortAudioCallback, this);

	if (Status != paNoError)
	{
		F_TRACE("  Failed: \"%s\"\n", Pa_GetErrorText(Status));
		return false;
	}

	const PaHostApiInfo *pHostAPI = Pa_GetHostApiInfo( Pa_GetDefaultHostApi() );
	const PaStreamInfo* pStreamInfo = Pa_GetStreamInfo(m_pImplData->m_pStream);
	const PaDeviceInfo* pDeviceInfo = Pa_GetDeviceInfo( Pa_GetDefaultOutputDevice() );

	F_TRACE("%s running %s at %i Hz, 16-bit %s with %i ms latency\n", pDeviceInfo->name, pHostAPI->name, SampleRate, "Stereo", int(1000*pStreamInfo->outputLatency));

	// Initialize Mixer
	m_MixVolumeReduction = 2;
	CSoftwareMixer::Setup(this, NumSamples);

	// Start stream
	Pa_StartStream(m_pImplData->m_pStream);

	return true;
}

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// Function:	Close
// Description: N/A
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
bool CAudioDevice::Close()
{
	Pa_StopStream(m_pImplData->m_pStream);
	Pa_CloseStream(m_pImplData->m_pStream);
	Pa_Terminate();

	m_pMusicCallback = 0x0;

	return true;
}

#endif
