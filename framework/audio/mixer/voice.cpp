// ----------------------------------------------------------------
// File: voice.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <framework/base/cpu/v128.h>
#include <framework/base/math/math.h>
#include <framework/audio/audiodrv.h>
#include "waveform.h"
#include "submixvoice.h"
#include "voice.h"

// Configuration
#define MIXER_INTERPOLATION

// Precision
const int32 FracBits = 24;
const int32 FracMask = (1UL << FracBits) - 1;
const int32 MixingSampleRateRcpBits = 32;

// ----------------------------------------------------------------
// Function:	SampleMonoData
// Description: Sample a mono signal. Supports interpolation
// ----------------------------------------------------------------
F_FORCEINLINE static void SampleMonoData(int32& rOutput, const int16* pData, const int64& Position)
{
#ifdef MIXER_INTERPOLATION
	const int32 iSample = int32(Position >> FracBits);
	const int32 Weight = int32(Position & FracMask);
	const int32 Data0 = pData[iSample];
	const int32 Data1 = pData[iSample + 1];

	rOutput = Data0 + int32(int64(Data1 - Data0) * Weight >> FracBits);
#else
	rOutput = pData[Position >> FracBits];
#endif
}

// ----------------------------------------------------------------
// Function:	FVoice
// Description: N/A
// ----------------------------------------------------------------
FVoice::FVoice(FSubmixVoice* pSend, int MixingSampleRate)
{
	F_ASSERT(pSend != nullptr);

	m_pSend = pSend;
	m_pWaveform = nullptr;
	m_MixingSampleRateRcp = (uint64(1) << (FracBits + MixingSampleRateRcpBits)) / MixingSampleRate;
	m_Position = 0;
	m_ResumePosition = -1;
	m_Speed = 0;
	m_SampleRate = 0;
	m_LoopStart = 0;
	m_LoopEnd = 0;
	m_Panning = 0;
	m_Volume = 128;
	m_PlayMode = PLAYMODE_ONE_SHOT;
	m_Flags = 0;

	m_InternalVolumeL = 128;
	m_InternalVolumeR = 128;
	m_ScaledDataLength = 0;
	m_ScaledLoopStart = 0;
	m_ScaledLoopEnd = 0;

	pSend->Add(this);
}

// ----------------------------------------------------------------
// Function:	~FVoice
// Description: N/A
// ----------------------------------------------------------------
FVoice::~FVoice()
{
	m_pSend->Remove(this);
}

// ----------------------------------------------------------------
// Function:	Start
// Description: N/A
// ----------------------------------------------------------------
bool FVoice::Start(uint SampleOffset)
{
	if (!m_pWaveform || SampleOffset >= m_pWaveform->GetNumSamples())
		return false;

	m_Position = int64(SampleOffset) << FracBits;
	m_Flags = FLAG_PLAYING;

	if (SampleOffset == 0)
	{
		m_InternalVolumeL = m_Volume * (64 - m_Panning) >> 6;
		m_InternalVolumeR = m_Volume * (64 + m_Panning) >> 6;
	}
	else
	{
		m_InternalVolumeL = 0;
		m_InternalVolumeR = 0;
	}

	return true;
}

// ----------------------------------------------------------------
// Function:	Stop
// Description: N/A
// ----------------------------------------------------------------
bool FVoice::Stop()
{
	if (m_Flags & FLAG_PLAYING)
	{
		if (m_InternalVolumeL == 0 && m_InternalVolumeR == 0)
			m_Flags &= ~(FLAG_PLAYING | FLAG_STOPPING);
		else
			m_Flags |= FLAG_STOPPING;

		m_Flags |= FLAG_CAN_RESUME;
		m_ResumePosition = m_Position;

		return true;
	}

	return false;
}

// ----------------------------------------------------------------
// Function:	Resume
// Description: N/A
// ----------------------------------------------------------------
bool FVoice::Resume()
{
	if (m_Flags & FLAG_CAN_RESUME)
	{
		F_ASSERT(m_ResumePosition != - 1);

		m_Flags |= FLAG_PLAYING;
		m_Flags &= ~FLAG_CAN_RESUME;
		m_Position = m_ResumePosition;
		m_ResumePosition = -1;

		return true;
	}

	return false;
}

// ----------------------------------------------------------------
// Function:	SetVolume
// Description: N/A
// ----------------------------------------------------------------
void FVoice::SetVolume(int Volume)
{
	F_ASSERT(Volume >= 0 && Volume <= 255);
	m_Volume = Volume;
}

// ----------------------------------------------------------------
// Function:	SetPanning
// Description: N/A
// ----------------------------------------------------------------
void FVoice::SetPanning(int Panning)
{
	F_ASSERT(Panning >= -64 && Panning <= 64);
	m_Panning = Panning;
}

// ----------------------------------------------------------------
// Function:	SetSampleRate
// Description: N/A
// ----------------------------------------------------------------
void FVoice::SetSampleRate(uint SampleRate)
{
	if (SampleRate != m_SampleRate)
	{
		m_SampleRate = SampleRate;
		m_Speed = int32(SampleRate * m_MixingSampleRateRcp >> MixingSampleRateRcpBits);
	}
}

// ----------------------------------------------------------------
// Function:	SetWaveform
// Description: N/A
// ----------------------------------------------------------------
void FVoice::SetWaveform(const FWaveform* pWaveform, LPlayMode PlayMode, uint LoopStart, uint LoopEnd)
{
	if (PlayMode != PLAYMODE_ONE_SHOT)
		F_ASSERT(LoopStart < LoopEnd);

	m_PlayMode = PlayMode;
	m_pWaveform = pWaveform;
	m_LoopStart = LoopStart;
	m_LoopEnd = LoopEnd;
	m_ScaledLoopStart = int64(LoopStart) << FracBits;
	m_ScaledLoopEnd = int64(LoopEnd) << FracBits;
	m_ScaledDataLength = int64(pWaveform->GetNumSamples()) << FracBits;
}

// ----------------------------------------------------------------
// Function:	GetPosition
// Description: N/A
// ----------------------------------------------------------------
int32 FVoice::GetPosition() const
{
	return int32(m_Position >> FracBits);
}

// ----------------------------------------------------------------
// Function:	Mix
// Description: N/A
// ----------------------------------------------------------------
void FVoice::Mix(int32* pBuffer, int nFrames, int nChannels)
{
	F_ASSERT(nChannels == 2);

	if ((m_Flags & FLAG_PLAYING) == 0)
		return;

	const bool bStopping = (m_Flags & FLAG_STOPPING) != 0;
	uint16 CurrentVolumeL = m_InternalVolumeL;
	uint16 CurrentVolumeR = m_InternalVolumeR;

	if (bStopping && CurrentVolumeL == 0 && CurrentVolumeR == 0)
	{
		m_Flags &= ~(FLAG_PLAYING | FLAG_STOPPING);
		return;
	}

	const uint16 TargetVolumeL = bStopping ? 0 : (m_Volume * (64 - m_Panning) >> 6);
	const uint16 TargetVolumeR = bStopping ? 0 : (m_Volume * (64 + m_Panning) >> 6);
	const int16* pWaveformData = m_pWaveform->GetPCM();
	int32 Data;

	while ((m_Flags & FLAG_PLAYING) && nFrames--)
	{
		SampleMonoData(Data, pWaveformData, m_Position);

		if (TargetVolumeL > CurrentVolumeL)
			++CurrentVolumeL;
		else if (TargetVolumeL < CurrentVolumeL)
			--CurrentVolumeL;

		if (TargetVolumeR > CurrentVolumeR)
			++CurrentVolumeR;
		else if (TargetVolumeR < CurrentVolumeR)
			--CurrentVolumeR;

		*pBuffer++ += Data * CurrentVolumeL; // Apply Volume and Panning
		*pBuffer++ += Data * CurrentVolumeR; // Apply Volume and Panning

		Step();
	}

	m_InternalVolumeL = CurrentVolumeL;
	m_InternalVolumeR = CurrentVolumeR;
}

// ----------------------------------------------------------------
// Function:	Step
// Description: N/A
// ----------------------------------------------------------------
void FVoice::Step()
{
	if (m_PlayMode == PLAYMODE_ONE_SHOT)
	{
		// Normal playback
		m_Position += m_Speed;

		if (m_Position >= m_ScaledDataLength)
			m_Flags &= ~FLAG_PLAYING;
	}
	else if (m_PlayMode == PLAYMODE_LOOP_FORWARD)
	{
		// Looped playback
		m_Position += m_Speed;

		while (m_Position >= m_ScaledLoopEnd)
			m_Position -= m_ScaledLoopEnd - m_ScaledLoopStart;
	}
	else// if (m_PlayMode == PLAYMODE_LOOP_PINGPONG)
	{
		// Ping-pong looped playback
		if (m_Flags & FLAG_REVERSE)
		{
			m_Position -= m_Speed;

			if (m_Position < m_ScaledLoopStart)
			{
				m_Position = m_ScaledLoopStart + (m_ScaledLoopStart - m_Position);
				m_Flags &= ~FLAG_REVERSE;
			}
		}
		else
		{
			m_Position += m_Speed;

			if (m_Position >= m_ScaledLoopEnd)
			{
				m_Position = m_ScaledLoopEnd - (m_Position - m_ScaledLoopEnd);
				m_Flags |= FLAG_REVERSE;
			}
		}
	}
}
