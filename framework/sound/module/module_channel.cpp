// ----------------------------------------------------------------
// File: module_channel.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <framework/math/math.h>
#include <framework/sound/soundserver.h>
#include <framework/sound/mixer.h>
#include "module.h"

#include <framework/base/log.h>

using namespace NFramework;

// Vibrato Table taken from ProTracker
static int16 VibratoTable[64] = {
	 0  ,  24,   49 ,  74 ,  97 ,  120,  141,  161,
	 180,  197,  212,  224,  235,  244,  250,  253,
	 255,  253,  250,  244,  235,  224,  212,  197,
	 180,  161,  141,  120,  97 ,  74 ,  49 ,  24 ,
	 0  ,  -24, -49 , -74,  -97 , -120, -141, -161,
	-180, -197, -212, -224, -235, -244, -250, -253,
	-255, -253, -250, -244, -235, -224, -212, -197,
	-180, -161, -141, -120, -97 , -74 ,  -49, -24
};

// ----------------------------------------------------------------
// Name:		Init
// Description: None
// ----------------------------------------------------------------
void CModule::CChannel::Init(CModule *_pModule, CMixerChannel *_pChannel)
{
	m_pModule = _pModule;
	m_pMixerChannel = _pChannel;
}

// ----------------------------------------------------------------
// Name:		Prepare
// Description: None
// ----------------------------------------------------------------
void CModule::CChannel::Prepare()
{
	m_pMixerChannel->SetVolume(0);
	m_pMixerChannel->SetStereo(false);
	m_pInstrument = 0x0;
	m_pSample = 0x0;
	m_Changes = ~0;
	m_Period = 0;
	m_Volume = 0;
	m_Pan = 128;

	// Reset effects
	m_SlideSpeed = 0;
	m_SlideTo = 0;
	m_SlideToSpeed = 0;
	m_VolumeSlideSpeed = 0;
	m_FineSlideSpeed = 0;
	m_FineVolumeSlideSpeed = 0;
	m_VibratoPosition = 0;
	m_VibratoSpeed = 0;
	m_VibratoDepth = 0;
	m_SampleOffset = 0;
	m_RetrigNote = 0;
	m_PatternRepeatStart = -1;
	m_PatternRepeatCount = -1;

	ResetNote();
	ResetInstrument();
}

// ----------------------------------------------------------------
// Name:		ResetNote
// Description: None
// ----------------------------------------------------------------
void CModule::CChannel::ResetNote()
{
	m_VibratoPosition = 0;
	m_pMixerChannel->ResetPosition();
}

// ----------------------------------------------------------------
// Name:		ResetInstrument
// Description: None
// ----------------------------------------------------------------
void CModule::CChannel::ResetInstrument()
{
	if (m_pSample)
	{
		m_Volume = m_pSample->m_Volume;
		m_Pan = m_pSample->m_Pan;

		m_Changes |= EChange_Volume | EChange_Pan;
	}

	m_VolEnvelopePosition = 0;
	m_PanEnvelopePosition = 0;
	m_FadeOutVolume = 0x8000;
	m_EnvelopeVolume = 64;
	m_EnvelopePanning = 32;
	m_KeyOff = false;
}

// ----------------------------------------------------------------
// Name:		OnKeyOff
// Description: None
// ----------------------------------------------------------------
void CModule::CChannel::OnKeyOff()
{
	m_KeyOff = true;

	if (m_pInstrument && !m_pInstrument->m_VolEnvelopeType)
		StopSample();
}

// ----------------------------------------------------------------
// Name:		SetSample
// Description: None
// ----------------------------------------------------------------
void CModule::CChannel::SetSample(CSample *_pSample)
{
	// Volume and Pitch is assumed to already been set
	m_pMixerChannel->SetData(_pSample->m_Data.LinearAddress(), _pSample->m_Data.Length());
	m_pMixerChannel->SetPlayMode(_pSample->m_PlayMode);
	m_pMixerChannel->SetLoopStart(_pSample->m_LoopStart);
	m_pMixerChannel->SetLoopEnd(_pSample->m_LoopEnd);
}

// ----------------------------------------------------------------
// Name:		SetPeriod
// Description: None
// ----------------------------------------------------------------
void CModule::CChannel::SetPeriod(int _Period)
{
	m_Period = _Period;
	m_Changes |= EChange_Period;
}

// ----------------------------------------------------------------
// Name:		SetVolume
// Description: None
// ----------------------------------------------------------------
void CModule::CChannel::SetVolume(int _Volume)
{
	m_Volume = _Volume;
	m_Changes |= EChange_Volume;
}

// ----------------------------------------------------------------
// Name:		SetPan
// Description: None
// ----------------------------------------------------------------
void CModule::CChannel::SetPan(int _Pan)
{
	m_Pan = _Pan;
	m_Changes |= EChange_Pan;
}

// ----------------------------------------------------------------
// Name:		TriggSample
// Description: None
// ----------------------------------------------------------------
void CModule::CChannel::TriggSample()
{
	m_pMixerChannel->Enable();
}

// ----------------------------------------------------------------
// Name:		StopSample
// Description: None
// ----------------------------------------------------------------
void CModule::CChannel::StopSample()
{
	m_pMixerChannel->Disable();
	m_Changes = 0;
}

// ----------------------------------------------------------------
// Name:		ApplyChanges
// Description: None
// ----------------------------------------------------------------
void CModule::CChannel::ApplyChanges()
{
	if (m_Changes & EChange_Period)
	{
		int Period;

		if (m_PeriodAdd)
			Period = Max(1, m_Period + m_PeriodAdd);
		else
			Period = m_Period;
		
		m_pMixerChannel->SetFrequency(m_pModule->ComputeFrequency(Period));
	}

	if (m_Changes & EChange_Volume)
	{
		uint64 ChannelVolume;
		
		if (m_VolumeAdd)
			ChannelVolume = Clamp(int(m_Volume) + int(m_VolumeAdd), 0, 64);
		else
			ChannelVolume = m_Volume;

		uint64 FinalVolume = uint64(m_FadeOutVolume) * uint64(m_EnvelopeVolume) * uint64(m_pModule->m_GlobalVolume) * ChannelVolume;
		m_pMixerChannel->SetVolume(FinalVolume >> 26);
	}

	if (m_Changes & EChange_Pan)
	{
		int32 FinalPan = m_Pan + ((m_EnvelopePanning - 32) * (128 - NMath::Abs(m_Pan - 128)) >> 5);
		m_pMixerChannel->SetPan(Clamp((FinalPan >> 1) - 64, -64, 64));
	}
	
	m_Changes = 0;
}			

// ----------------------------------------------------------------
// Name:		ProcessEnvelopes
// Description: None
// ----------------------------------------------------------------
void CModule::CChannel::ProcessEnvelopes()
{
	if (!m_pInstrument)
		return;

	// Volume Fade Out
	if (m_KeyOff && m_pInstrument->m_VolumeFadeOut)
	{
		int FadeOutVolume = int(m_FadeOutVolume) - m_pInstrument->m_VolumeFadeOut;

		if (FadeOutVolume <= 0)
			StopSample();
		else
			m_Changes |= EChange_Volume;
	}

	// Volume Envelope
	if (m_pInstrument->m_VolEnvelopeType)
	{
		m_EnvelopeVolume = m_pInstrument->ProcessVolumeEnvelope(m_VolEnvelopePosition, m_KeyOff);
		m_Changes |= EChange_Volume;
	}

	// Panning Envelope
	if (m_pInstrument->m_PanEnvelopeType)
	{
		m_EnvelopePanning = m_pInstrument->ProcessPanningEnvelope(m_PanEnvelopePosition, m_KeyOff);
		m_Changes |= EChange_Pan;
	}
}

// ----------------------------------------------------------------
// Name:		ProcessEffect
// Description: None
// ----------------------------------------------------------------
void CModule::CChannel::ProcessEffect(int _Tick)
{
	m_VolumeAdd = 0;
	m_PeriodAdd = 0;
	
	// Effects
	switch (m_Effect)
	{
		case EEffect_Arpeggio:
			switch (_Tick % 3)
			{
				case 0:
					m_pMixerChannel->SetFrequency(m_pModule->ComputeFrequency(m_pModule->ComputePeriod(m_Note, m_pSample->m_FineTune)));
					break;

				case 1:
					m_pMixerChannel->SetFrequency(m_pModule->ComputeFrequency(m_pModule->ComputePeriod(m_Note + (m_EffectParam >> 4), m_pSample->m_FineTune)));
					break;

				case 2:
					m_pMixerChannel->SetFrequency(m_pModule->ComputeFrequency(m_pModule->ComputePeriod(m_Note + (m_EffectParam & 0xF), m_pSample->m_FineTune)));
					break;
			}

			break;

		case EEffect_SlideUp:
			DoSlide(-m_EffectParam);
			break;

		case EEffect_SlideDown:
			DoSlide(m_EffectParam);
			break;

		case EEffect_SlideTo:
			DoSlideTo();
			break;

		case EEffect_VolumeSlide:
			DoVolumeSlide();
			break;

		case EEffect_SlideTo_VolumeSlide:
			DoSlideTo();
			DoVolumeSlide();
			break;

		case EEffect_Vibrato_VolumeSlide:
			DoVibrato();
			DoVolumeSlide();
			break;

		case EEffect_Vibrato:
			DoVibrato();
			break;

		case EEffect_Tremolo:
			DoTremolo();
			break;

		case EEffect_RetrigNote:
			if (m_RetrigNote && _Tick % m_RetrigNote == 0)
				m_pMixerChannel->SetPosition(0);
			break;

		case EEffect_NoteDelay:
			if (_Tick == m_EffectParam)
				TriggSample();
			break;

		case EEffect_NoteCut:
			if (_Tick == m_EffectParam)
				m_pMixerChannel->Disable();
			break;
	}

	ApplyChanges();
}

// ----------------------------------------------------------------
// Name:		ProcessVolumeColumn
// Description: None
// ----------------------------------------------------------------
void CModule::CChannel::ProcessVolumeColumn(uint8 _Data)
{
	if (_Data >= 0x10 && _Data <= 0x50)
	{
		SetVolume(_Data - 0x10);
		return;
	}

	switch (_Data >> 4)
	{
		case 0x8:
			DoFineVolumeSlide(-(_Data & 0xF));
			return;

		case 0x9:
			DoFineVolumeSlide(_Data & 0xF);
			return;

		case 0xC:
			SetPan((_Data & 0xF) * 255 / 0xF);
			return;
	}

	CLog::Write("DEBUG: unknown volume column value '%x'\n", _Data);
}

// ----------------------------------------------------------------
// Name:		InitSlide
// Description: None
// ----------------------------------------------------------------
void CModule::CChannel::InitSlide(int _Speed)
{
	if (_Speed)
		m_SlideSpeed = _Speed << m_pModule->m_EffectAmp;
}

// ----------------------------------------------------------------
// Name:		InitSlideTo
// Description: None
// ----------------------------------------------------------------
void CModule::CChannel::InitSlideTo(int _Period, int _Speed)
{
	if (_Period)
		m_SlideTo = _Period;

	if (_Speed)
		m_SlideToSpeed = _Speed << m_pModule->m_EffectAmp;
}

// ----------------------------------------------------------------
// Name:		InitVolumeSlide
// Description: None
// ----------------------------------------------------------------
void CModule::CChannel::InitVolumeSlide(int _Speed)
{
	if (_Speed)
		m_VolumeSlideSpeed = _Speed;
}

// ----------------------------------------------------------------
// Name:		InitVibrato
// Description: None
// ----------------------------------------------------------------
void CModule::CChannel::InitVibrato(int _Speed, int _Depth)
{
	if (_Speed)
		m_VibratoSpeed = _Speed;

	if (_Depth)
		m_VibratoDepth = _Depth << m_pModule->m_EffectAmp;
}

// ----------------------------------------------------------------
// Name:		InitRetrigNote
// Description: None
// ----------------------------------------------------------------
void CModule::CChannel::InitRetrigNote(int _Rate)
{
	if (_Rate)
		m_RetrigNote = _Rate;
}

// ----------------------------------------------------------------
// Name:		DoSlide
// Description: None
// ----------------------------------------------------------------
void CModule::CChannel::DoSlide(int _Amount)
{
	m_Period += m_SlideSpeed;

	if (m_Period < 1)
		m_Period = 1;

	m_Changes |= EChange_Period;
}

// ----------------------------------------------------------------
// Name:		DoSlideTo
// Description: None
// ----------------------------------------------------------------
void CModule::CChannel::DoSlideTo()
{
	if (m_Period < m_SlideTo)
	{
		m_Period += m_SlideToSpeed;

		if (m_Period > m_SlideTo)
			m_Period = m_SlideTo;
	}
	else if (m_Period > m_SlideTo)
	{
		m_Period -= m_SlideToSpeed;

		if (m_Period < m_SlideTo)
			m_Period = m_SlideTo;

		if (m_Period < 1)
			m_Period = 1;
	}

	m_Changes |= EChange_Period;
}

// ----------------------------------------------------------------
// Name:		DoVolumeSlide
// Description: None
// ----------------------------------------------------------------
void CModule::CChannel::DoVolumeSlide()
{
	m_Volume = Clamp(m_Volume + m_VolumeSlideSpeed, 0, 64);
	m_Changes |= EChange_Volume;
}

// ----------------------------------------------------------------
// Name:		DoFineSlide
// Description: None
// ----------------------------------------------------------------
void CModule::CChannel::DoFineSlide(int _Speed)
{
	if (_Speed)
		m_FineSlideSpeed = _Speed << m_pModule->m_EffectAmp;

	m_Period = Max(1, m_Period - m_FineSlideSpeed);
	m_Changes |= EChange_Period;
}

// ----------------------------------------------------------------
// Name:		DoFineVolumeSlide
// Description: None
// ----------------------------------------------------------------
void CModule::CChannel::DoFineVolumeSlide(int _Speed)
{
	if (_Speed)
		m_FineVolumeSlideSpeed = _Speed << m_pModule->m_EffectAmp;

	m_Volume = Clamp(m_Volume - m_FineVolumeSlideSpeed, 0, 64);
	m_Changes |= EChange_Volume;
}

// ----------------------------------------------------------------
// Name:		DoVibrato
// Description: None
// ----------------------------------------------------------------
void CModule::CChannel::DoVibrato()
{
	m_Changes |= EChange_Period;
	m_PeriodAdd = (m_VibratoDepth * VibratoTable[m_VibratoPosition]) >> 7;
	m_VibratoPosition = (m_VibratoPosition + m_VibratoSpeed) & 63;
}

// ----------------------------------------------------------------
// Name:		DoTremolo
// Description: None
// ----------------------------------------------------------------
void CModule::CChannel::DoTremolo()
{
	m_Changes |= EChange_Volume;
	m_VolumeAdd = (m_VibratoDepth * VibratoTable[m_VibratoPosition]) >> 6;
	m_VibratoPosition = (m_VibratoPosition + m_VibratoSpeed) & 63;
}

// ----------------------------------------------------------------
// Name:		DoSampleOffset
// Description: None
// ----------------------------------------------------------------
void CModule::CChannel::DoSampleOffset(int _SampleOffset)
{
	if (_SampleOffset)
		m_SampleOffset = _SampleOffset;

	m_pMixerChannel->SetPosition(m_SampleOffset);
}

// ----------------------------------------------------------------
// Name:		DoPatternRepeat
// Description: None
// ----------------------------------------------------------------
int CModule::CChannel::DoPatternRepeat()
{
	int Res = -1;

	if (!m_EffectParam)
	{
		// Set start position
		m_PatternRepeatStart = m_pModule->m_CurrentRow;
	}
	else if (m_PatternRepeatStart != -1)
	{
		// Set repeat count
		if (m_PatternRepeatCount == -1)
			m_PatternRepeatCount = m_EffectParam;

		// Jump back
		if (m_PatternRepeatCount > 0)
			Res = m_PatternRepeatStart;

		// End of repeat
		if (--m_PatternRepeatCount == -1)
			m_PatternRepeatStart = -1;
	}

	return Res;
}
