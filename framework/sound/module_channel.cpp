// ----------------------------------------------------------------
// File: module_channel.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include "soundserver.h"
#include "module.h"
#include "mixer.h"

using namespace NFramework;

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
// Name:		SetModule
// Description: None
// ----------------------------------------------------------------
void CModule::CChannel::SetModule(CModule *_pModule)
{
	m_pModule = _pModule;
}

// ----------------------------------------------------------------
// Name:		Reset
// Description: None
// ----------------------------------------------------------------
void CModule::CChannel::Reset()
{
	m_pMixerChannel->m_Volume = 0;
	m_pMixerChannel->m_Stereo = false;
	m_pSample = 0x0;

	m_VibratoPosition = 0;
	m_VibratoSpeed = 0;
	m_VibratoDepth = 0;

	m_iInstrument = -1;
	m_Period = 0;
	m_Volume = 0;
	m_SlideTo = 1;
	m_SlideSpeed = 0;
	m_SampleOffset = 0;
}

// ----------------------------------------------------------------
// Name:		SetSample
// Description: None
// ----------------------------------------------------------------
void CModule::CChannel::SetSample(CSample *_pSample)
{
	// Volume and Pitch is assumed to already been set
	m_pMixerChannel->m_pData		= _pSample->m_Data.LinearAddress();
	m_pMixerChannel->m_DataLength	= _pSample->m_Data.Length();
	m_pMixerChannel->m_PlayMode		= _pSample->m_PlayMode;
	m_pMixerChannel->m_LoopStart	= _pSample->m_LoopStart;
	m_pMixerChannel->m_LoopEnd		= _pSample->m_LoopEnd;
	m_pMixerChannel->m_Position		= 0;
}

// ----------------------------------------------------------------
// Name:		Trigg
// Description: None
// ----------------------------------------------------------------
void CModule::CChannel::Trigg()
{
	m_VibratoPosition = 0;
	m_pMixerChannel->Enable();
}

// ----------------------------------------------------------------
// Name:		UpdateMixerPeriod
// Description: None
// ----------------------------------------------------------------
void CModule::CChannel::UpdateMixerPeriod(int _NewPeriod)
{
	m_pMixerChannel->SetFrequency(m_pModule->ComputeFrequency(_NewPeriod));
}

// ----------------------------------------------------------------
// Name:		UpdateMixerVolume
// Description: None
// ----------------------------------------------------------------
void CModule::CChannel::UpdateMixerVolume(int _NewVolume)
{
	m_pMixerChannel->m_Volume = m_Volume << 1;
}

// ----------------------------------------------------------------
// Name:		ProcessEffect
// Description: None
// ----------------------------------------------------------------
void CModule::CChannel::ProcessEffect(int _Tick)
{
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
			if (_Tick % m_EffectParam == 0)
				m_pMixerChannel->SetPosition(0);
			break;

		case EEffect_NoteDelay:
			if (_Tick == m_EffectParam)
				m_pMixerChannel->Disable();
			break;

		case EEffect_NoteCut:
			break;
	}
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
		m_SlideSpeed = _Speed;
}

// ----------------------------------------------------------------
// Name:		DoSlideTo
// Description: None
// ----------------------------------------------------------------
void CModule::CChannel::DoSlideTo()
{
	if (m_Period < m_SlideTo)
	{
		m_Period += m_SlideSpeed << 2;

		if (m_Period > m_SlideTo)
			m_Period = m_SlideTo;
	}
	else if (m_Period > m_SlideTo)
	{
		m_Period -= m_SlideSpeed << 2;

		if (m_Period < m_SlideTo)
			m_Period = m_SlideTo;

		if (m_Period < 1)
			m_Period = 1;
	}

	UpdateMixerPeriod(m_Period);
}

// ----------------------------------------------------------------
// Name:		DoSlide
// Description: None
// ----------------------------------------------------------------
void CModule::CChannel::DoSlide(int _Amount)
{
	m_Period += _Amount;

	if (m_Period < 1)
		m_Period = 1;

	UpdateMixerPeriod(m_Period);
}

// ----------------------------------------------------------------
// Name:		DoVolumeSlide
// Description: None
// ----------------------------------------------------------------
void CModule::CChannel::DoVolumeSlide()
{
	int Up = m_EffectParam >> 4;
	int Down = m_EffectParam & 0xF;

	if (Up > 0 && Down > 0)
		return;

	int Volume = m_Volume + Up - Down;

	m_Volume = Clamp(Volume, 0, 64);
	UpdateMixerVolume(m_Volume);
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
		m_VibratoDepth = _Depth;
}

// ----------------------------------------------------------------
// Name:		DoVibrato
// Description: None
// ----------------------------------------------------------------
void CModule::CChannel::DoVibrato()
{
	int Vibrato = (m_VibratoDepth * VibratoTable[m_VibratoPosition]) >> 7;
	int Period = m_Period + Vibrato;

	if (Period < 1)
		Period = 1;

	UpdateMixerPeriod(Period);

	m_VibratoPosition = (m_VibratoPosition + m_VibratoSpeed) & 63;
}

// ----------------------------------------------------------------
// Name:		DoTremolo
// Description: None
// ----------------------------------------------------------------
void CModule::CChannel::DoTremolo()
{
	int Vibrato = (m_VibratoDepth * VibratoTable[m_VibratoPosition]) >> 7;
	int Volume = m_Volume + Vibrato;

	UpdateMixerVolume(Clamp(Volume, 0, 64));

	m_VibratoPosition = (m_VibratoPosition + m_VibratoSpeed) & 63;
}
