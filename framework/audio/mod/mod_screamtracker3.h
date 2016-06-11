// ----------------------------------------------------------------
// File: mod_screamtracker3.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#pragma once

#ifdef MODULE_S3M

#include <framework/base/random/random.h>
#include "mod_tables.h"
#include "mod_track.h"

// ----------------------------------------------------------------
// Class:		FMODTrack_ScreamTracker3
// Description: Scream Tracker 3 emulation
// ----------------------------------------------------------------
class FMODTrack_ScreamTracker3 : public FMODTrack
{
public:
	enum
	{
		FLAG_0VOL_OPTIMIZATION				= 8,
		FLAG_AMIGA_LIMITS					= 16,
		FLAG_ST300_VOLUMESLIDES				= 64,

		EFFECT_SET_SPEED					= 0x1,
		EFFECT_JUMP_TO_ORDER				= 0x2,
		EFFECT_PATTERN_BREAK				= 0x3,
		EFFECT_VOLUME_SLIDE					= 0x4,
		EFFECT_PORTA_DOWN					= 0x5,
		EFFECT_PORTA_UP						= 0x6,
		EFFECT_TONE_PORTA					= 0x7,
		EFFECT_VIBRATO						= 0x8,
		EFFECT_TREMOR						= 0x9,
		EFFECT_ARPEGGIO						= 0xA,
		EFFECT_VOLSLIDE_VIBRATO				= 0xB,
		EFFECT_VOLSLIDE_TONE_PORTA			= 0xC,
		EFFECT_SAMPLE_OFFSET				= 0xF,
		EFFECT_RETRIG						= 0x11,
		EFFECT_TREMOLO						= 0x12,
		EFFECT_S_COMMANDS					= 0x13,
		EFFECT_SET_TEMPO					= 0x14,
		EFFECT_FINE_VIBRATO					= 0x15,
		EFFECT_SET_GLOBAL_VOLUME			= 0x16,

		EFFECT_S_SET_GLISSANDO				= 0x1,
		EFFECT_S_SET_FINETUNE				= 0x2,
		EFFECT_S_SET_VIBRATO_WAVEFORM		= 0x3,
		EFFECT_S_SET_TREMOLO_WAVEFORM		= 0x4,
		EFFECT_S_SET_PAN_POSITION			= 0x8,
		EFFECT_S_PATTERN_LOOP				= 0xB,
		EFFECT_S_NOTE_CUT					= 0xC,
		EFFECT_S_NOTE_DELAY					= 0xD,
		EFFECT_S_PATTERN_DELAY				= 0xE,
	};

	// ----------------------------------------------------------------
	// Function:	OnInitialize
	// Description: N/A
	// ----------------------------------------------------------------
	void OnInitialize()
	{
		m_TrigPeriod = -1;
		m_ArpeggioNotes = 0;
		m_PortaSpeed = 0;
		m_TonePortaPeriod = 0;
		m_TonePortaSpeed = 0;
		m_VolumeSlideSpeed = 0;
		m_VibratoPosition = 0;
		m_VibratoSpeed = 0;
		m_VibratoDepth = 0;
		m_TremoloPosition = 0;
		m_TremoloSpeed = 0;
		m_TremoloDepth = 0;
		m_WaveControl = 0;
		m_SampleOffset = 0;
		m_RetrigTick = 0;
		m_RetrigRate = 0;
		m_RetrigVol = 0;
		m_TremorTick = 0;
		m_TremorOn = 1;
		m_TremorOff = 1;
		m_0VolOptimization = 0;
		m_bKeyOff = false;

		m_PatternLoopStart = 0;
		m_PatternLoopCount = -1;

		ResetInstrument();
	}

	// ----------------------------------------------------------------
	// Function:	IsTonePortamento
	// Description: N/A
	// ----------------------------------------------------------------
	bool IsTonePortamento() const
	{
		const int c = m_Note.m_Effect;

		return c == EFFECT_TONE_PORTA || c == EFFECT_VOLSLIDE_TONE_PORTA;
	}

	// ----------------------------------------------------------------
	// Function:	IsNoteDelay
	// Description: N/A
	// ----------------------------------------------------------------
	bool IsNoteDelay() const
	{
		return m_Note.m_Effect == EFFECT_S_COMMANDS && m_Note.GetEffectParam0() == EFFECT_S_NOTE_DELAY;
	}

	// ----------------------------------------------------------------
	// Function:	IsKeyOff
	// Description: N/A
	// ----------------------------------------------------------------
	bool IsKeyOff() const
	{
		return m_Note.m_Note == MOD_NOTE_KEYOFF;
	}

	// ----------------------------------------------------------------
	// Function:	GetFineTune
	// Description: N/A
	// ----------------------------------------------------------------
	int32 GetFineTune() const
	{
		// Set Finetune Command
		if (m_Note.m_Effect == EFFECT_S_COMMANDS && m_Note.GetEffectParam0() == EFFECT_S_SET_FINETUNE)
			return g_MODTable_S3MFinetuneFreq[m_Note.GetEffectParam1()];
		else
			return m_pSample->m_FineTune;
	}

	// ----------------------------------------------------------------
	// Function:	ResetPeriodAdd
	// Description: N/A
	// ----------------------------------------------------------------
	void ResetPeriodAdd()
	{
		const int p = m_PrevEffect;
		const int e = m_Note.m_Effect;

		// Portamento
		if (IsTonePortamento() || e == EFFECT_PORTA_DOWN || m_Note.m_Effect == EFFECT_PORTA_UP)
		{
			SetPeriod(m_Period + m_PeriodAdd);
			SetPeriodAdd(0);
		}
		// Volume slide
		else if (e == EFFECT_VOLUME_SLIDE || e == EFFECT_VOLSLIDE_VIBRATO || e == EFFECT_VOLSLIDE_TONE_PORTA)
		{
			if (m_bMuted)
				SetVolume(0);
			else
				SetVolume(m_Volume + m_VolumeAdd);

			SetVolumeAdd(0);
		}
		else if (p != 0x0 && e == 0x0)
			SetPeriodAdd(0);
	}

	// ----------------------------------------------------------------
	// Function:	ComputePeriod
	// Description: N/A
	// ----------------------------------------------------------------
	int ComputePeriod(int Note, int FineTune) const
	{
		return (8363 * 16 * g_MODTable_AmigaPeriod[0][Note % 12] >> (Note / 12)) / FineTune;
	}

	// ----------------------------------------------------------------
	// Function:	ComputeFrequency
	// Description: N/A
	// ----------------------------------------------------------------
	int ComputeFrequency(int Period) const
	{
		return 1712*8363 / Period;
	}

	// ----------------------------------------------------------------
	// Function:	ComputeChannelVolume
	// Description: N/A
	// ----------------------------------------------------------------
	int ComputeChannelVolume() const
	{
		return FClamp(int(m_Volume) + int(m_VolumeAdd), 0, 64);
	}

	// ----------------------------------------------------------------
	// Function:	ComputeChannelPan
	// Description: N/A
	// ----------------------------------------------------------------
	int ComputeChannelPan() const
	{
		return m_Pan;
	}

	// ----------------------------------------------------------------
	// Function:	ResetInstrument
	// Description: N/A
	// ----------------------------------------------------------------
	void ResetInstrument()
	{
		if (m_bKeyOff)
			RetrigVoice();

		SetVolumeAdd(0);

		if (m_pSample)
			SetVolume(m_pSample->m_Volume);

		m_bMuted = false;
		m_bKeyOff = false;
		m_MixerChanges |= MOD_MIXERCHANGE_VOLUME;
	}

	// ----------------------------------------------------------------
	// Function:	OnKeyOff
	// Description: N/A
	// ----------------------------------------------------------------
	void OnKeyOff()
	{
		m_bKeyOff = true;
		StopVoice();
	}

	// ----------------------------------------------------------------
	// Function:	HandleNewInstrument
	// Description: N/A
	// ----------------------------------------------------------------
	void HandleNewInstrument()
	{
		if (IsValidInstrument(m_Note.m_iInstrument))
		{
			m_iInstrument = m_Note.m_iInstrument;
			m_pInstrument = &m_pSong->GetInstrumentRef(m_iInstrument);
			m_iSample = 0;
			m_pSample = m_pInstrument->GetSamplePtr(0);

			ResetInstrument();
		}
	}

	// ----------------------------------------------------------------
	// Function:	HandleNewNote
	// Description: N/A
	// ----------------------------------------------------------------
	int16 HandleNewNote()
	{
		const bool bKeyOff = m_Note.m_Note == MOD_NOTE_KEYOFF;
		if (bKeyOff)
		{
			OnKeyOff();
			return 0;
		}

		m_NoteNumber = m_Note.m_Note;

		// Effects
		if ((m_WaveControl & 0xF) < 4)
			m_VibratoPosition = 0;

		if ((m_WaveControl >> 4) < 4)
			m_TremoloPosition = 0;

		// Period & Sample
		const bool bTonePorta = IsTonePortamento();
		int16 Period = 0;

		if (m_pSample)
		{
			// Calculate period value from note number and finetune
			Period = ComputePeriod(m_NoteNumber, GetFineTune());

			if (!bTonePorta || m_Period == 0)
			{
				SetPeriod(Period);
				if (!m_bKeyOff)
					RetrigVoice();

				m_TrigPeriod = Period;
			}
		}

		return Period;
	}

	// ----------------------------------------------------------------
	// Function:	OnProcessRow
	// Description: N/A
	// ----------------------------------------------------------------
	void OnProcessRow(FMODFlow* pFlow, const FMODSong::LNote& Note)
	{
		m_PrevEffect = m_Note.m_Effect;
		m_PrevEffectParam = m_Note.m_EffectParam;
		m_Note = Note;

		// If note is delayed, nothing to do
		// Note: Potential bug combined with m_PrevEffect
		if (IsNoteDelay())
			return;

		int16 Period = 0;

		// Instrument number
		if (m_Note.m_iInstrument != -1)
			HandleNewInstrument();

		// Note number
		if (m_Note.m_Note != -1 && m_iInstrument != -1)
			Period = HandleNewNote();

		// Effects
		InitEffects(pFlow, Period);
	}

	// ----------------------------------------------------------------
	// Function:	InitEffects
	// Description: N/A
	// ----------------------------------------------------------------
	void InitEffects(FMODFlow* pFlow, int Period)
	{
		ResetPeriodAdd();

		const uint8 Effect			= m_Note.m_Effect;
		const uint8 EffectParam		= m_Note.m_EffectParam;
		const uint8 EffectParam0	= EffectParam >> 4;
		const uint8 EffectParam1	= EffectParam & 0xF;
		const uint8 VolumeColumn	= m_Note.m_VolumeColumn;

		if (VolumeColumn > 0)
			SetVolume(VolumeColumn - 1);

		switch (Effect)
		{
			case 0x0:
				break;

			case EFFECT_SET_SPEED:
				/*if (EffectParam == 0)
					m_pPlayer->StopPlayback();
				else*/
					pFlow->SetSpeed( FMax(1, EffectParam) );
				break;

			case EFFECT_JUMP_TO_ORDER:
				pFlow->SetPatternJump(EffectParam);
				break;

			case EFFECT_PATTERN_BREAK:
				pFlow->SetPatternBreak(EffectParam0 * 10 + EffectParam1);
				break;

			case EFFECT_VOLSLIDE_VIBRATO:
			case EFFECT_VOLSLIDE_TONE_PORTA:
			case EFFECT_VOLUME_SLIDE:
				InitVolumeSlide(EffectParam);
				break;

			case EFFECT_PORTA_DOWN:
				InitPortaDown(EffectParam);
				break;

			case EFFECT_PORTA_UP:
				InitPortaUp(EffectParam);
				break;

			case EFFECT_TONE_PORTA:
				InitTonePorta(Period, EffectParam);
				break;

			case EFFECT_VIBRATO:
				InitVibrato(EffectParam0, EffectParam1);
				break;

			case EFFECT_TREMOR:
				InitTremor(EffectParam0, EffectParam1);
				break;

			case EFFECT_ARPEGGIO:
				InitArpeggio(EffectParam);
				break;

			case EFFECT_SAMPLE_OFFSET:
				DoSampleOffset(int32(EffectParam) << 8);
				break;

			case EFFECT_RETRIG:
				InitRetrig(EffectParam0, EffectParam1);
				break;

			case EFFECT_TREMOLO:
				InitTremolo(EffectParam0, EffectParam1);
				break;

			case EFFECT_S_COMMANDS:
			{
				switch (EffectParam0)
				{
					case EFFECT_S_SET_GLISSANDO:
						break;

					case EFFECT_S_SET_VIBRATO_WAVEFORM:
						m_WaveControl &= 0xF0;
						m_WaveControl |= EffectParam1;
						break;

					case EFFECT_S_SET_TREMOLO_WAVEFORM:
						m_WaveControl &= 0x0F;
						m_WaveControl |= EffectParam1 << 4;
						break;

					case EFFECT_S_SET_PAN_POSITION:
						SetPan(EffectParam1 * 256 / 16);
						break;

					case EFFECT_S_PATTERN_LOOP:
					{
						const int RepeatPos = DoPatternRepeat(pFlow, EffectParam1);
						if (RepeatPos != -1)
						{
							pFlow->SetPatternRepeatPos(RepeatPos);
						}
						break;
					}

					case EFFECT_S_PATTERN_DELAY:
						pFlow->SetPatternDelay(EffectParam1);
						break;
				}

				break;
			}

			case EFFECT_SET_TEMPO:
				if (EffectParam > 0x20)
					pFlow->SetBPM(EffectParam);
				else
					pFlow->SetBPM(0x7D);
				break;

			case EFFECT_FINE_VIBRATO:
				InitVibrato(EffectParam0, EffectParam1);
				break;

			case EFFECT_SET_GLOBAL_VOLUME:
				pFlow->SetGlobalVolume(EffectParam);
				break;
		}

		// 0 Volume Optimization
		if (m_pSong->HasFormatFlag(FLAG_0VOL_OPTIMIZATION))
		{
			if (IsPlaying() && m_Volume == 0)
			{
				if (m_0VolOptimization++ > 2)
				{
					StopVoice();
					m_0VolOptimization = 0;
				}
			}
			else
				m_0VolOptimization = 0;
		}
	}

	// ----------------------------------------------------------------
	// Function:	OnProcessEffects
	// Description: N/A
	// ----------------------------------------------------------------
	void OnProcessEffects(FMODFlow* pFlow)
	{
		const uint8 Effect			= m_Note.m_Effect;
		const uint8 EffectParam		= m_Note.m_EffectParam;
		const uint8 EffectParam0	= EffectParam >> 4;
		const uint8 EffectParam1	= EffectParam & 0xF;

		if (Effect == 0 && EffectParam == 0)
			return;

		const int Tick = pFlow->GetTick();

		switch (m_Note.m_Effect)
		{
			case 0x0:
				break;

			case EFFECT_VOLUME_SLIDE:
				DoVolumeSlide(Tick);
				break;

			case EFFECT_PORTA_DOWN:
				DoPortaDown(Tick);
				break;

			case EFFECT_PORTA_UP:
				DoPortaUp(Tick);
				break;

			case EFFECT_TONE_PORTA:
				DoTonePorta();
				break;

			case EFFECT_VIBRATO:
				DoVibrato();
				break;

			case EFFECT_TREMOR:
				DoTremor();
				break;

			case EFFECT_ARPEGGIO:
				DoArpeggio(Tick);
				break;

			case EFFECT_VOLSLIDE_VIBRATO:
				DoVolumeSlide(Tick);
				DoVibrato();
				break;

			case EFFECT_VOLSLIDE_TONE_PORTA:
				DoVolumeSlide(Tick);
				DoTonePorta();
				break;

			case EFFECT_RETRIG:
				DoRetrig();
				break;

			case EFFECT_TREMOLO:
				DoTremolo();
				break;

			case EFFECT_S_COMMANDS:
			{
				switch (EffectParam0)
				{
					case EFFECT_S_NOTE_CUT:
						DoNoteCut(EffectParam1, Tick);
						break;

					case EFFECT_S_NOTE_DELAY:
						DoNoteDelay(pFlow, EffectParam1);
						break;
				}

				break;
			}

			case EFFECT_FINE_VIBRATO:
				DoFineVibrato();
				break;
		}
	}

	// ----------------------------------------------------------------
	// Function:	InitArpeggio
	// Description: N/A
	// ----------------------------------------------------------------
	void InitArpeggio(int Notes)
	{
		if (Notes)
			m_ArpeggioNotes = Notes;

		DoArpeggio(0);
	}

	// ----------------------------------------------------------------
	// Function:	DoArpeggio
	// Description: N/A
	// ----------------------------------------------------------------
	void DoArpeggio(int Tick)
	{
		if (!m_pSample)
			return;

		const int Note0 = m_ArpeggioNotes >> 4;
		const int Note1 = m_ArpeggioNotes & 0xF;

		switch (Tick % 3)
		{
			case 0:
				SetPeriodAdd(m_TrigPeriod - m_Period);
				break;

			case 1:
				SetPeriodAdd( MOD_RaiseAmigaPeriod(m_TrigPeriod, Note0) - m_Period );
				break;

			case 2:
				SetPeriodAdd( MOD_RaiseAmigaPeriod(m_TrigPeriod, Note1) - m_Period );
				break;
		}
	}

	// ----------------------------------------------------------------
	// Function:	InitVolumeSlide
	// Description: N/A
	// ----------------------------------------------------------------
	void InitVolumeSlide(uint8 EffectParam)
	{
		if (EffectParam)
			m_VolumeSlideSpeed = EffectParam;

		SetPeriodAdd(0);
		DoVolumeSlide(0);
	}

	// ----------------------------------------------------------------
	// Function:	DoVolumeSlide
	// Description: N/A
	// ----------------------------------------------------------------
	void DoVolumeSlide(int Tick)
	{
		/*
		D11 = vol slide down by 1
		DFF = fine vol slide up by F
		DF0 = vol slide up by F
		D0F = vol slide down by F
		*/

		const int a = m_VolumeSlideSpeed >> 4;
		const int b = m_VolumeSlideSpeed & 0xF;

		const bool bFineVolSlideUp = a != 0x0 && b == 0xF;
		const bool bFineVolSlideDown = a == 0xF && b != 0x0;
		const bool bST300VolumeSlides = m_pSong->HasFormatFlag(FLAG_ST300_VOLUMESLIDES);

		if (bFineVolSlideUp || bFineVolSlideDown)
		{
			// Fine volume slides only on tick 0
			if (Tick > 0)
				return;

			if (bFineVolSlideUp)
			{
				if (m_Note.m_Effect != EFFECT_VOLSLIDE_VIBRATO &&
					m_Note.m_Effect != EFFECT_VOLSLIDE_TONE_PORTA) // ST3 bug
					SetVolume(m_Volume + a);	// Fine Volume Slide Up
			}
			else if (bFineVolSlideDown)
			{
				if (m_Note.m_Effect != EFFECT_VOLSLIDE_VIBRATO &&
					m_Note.m_Effect != EFFECT_VOLSLIDE_TONE_PORTA) // ST3 bug
					SetVolume(m_Volume - b);	// Fine Volume Slide Down
			}
		}
		else if (Tick > 0 || bST300VolumeSlides)
		{
			// Standard volume slide
			if (b)
				SetVolume(m_Volume - b);	// Volume Slide Down
			else if (a)
				SetVolume(m_Volume + a);	// Volume Slide Up
		}
	}

	// ----------------------------------------------------------------
	// Function:	InitPortaUp
	// Description: N/A
	// ----------------------------------------------------------------
	void InitPortaUp(uint8 EffectParam)
	{
		if (EffectParam)
			m_PortaSpeed = EffectParam;

		DoPortaUp(0);
	}

	// ----------------------------------------------------------------
	// Function:	DoPortaUp
	// Description: N/A
	// ----------------------------------------------------------------
	void DoPortaUp(int Tick)
	{
		const int a = m_PortaSpeed >> 4;
		const int b = m_PortaSpeed & 0xF;

		if (Tick == 0)
		{
			if (a == 0xF)
				DoFinePorta(-b);
			else if (a == 0xE)
				DoExtraFinePorta(-b);
		}
		else if (a != 0xF && a != 0xE)
		{
			m_Period -= m_PortaSpeed << 2;
			m_MixerChanges |= MOD_MIXERCHANGE_PERIOD;
		}
	}

	// ----------------------------------------------------------------
	// Function:	InitPortaDown
	// Description: N/A
	// ----------------------------------------------------------------
	void InitPortaDown(uint8 EffectParam)
	{
		if (EffectParam)
			m_PortaSpeed = EffectParam;

		DoPortaDown(0);
	}

	// ----------------------------------------------------------------
	// Function:	DoPortaDown
	// Description: N/A
	// ----------------------------------------------------------------
	void DoPortaDown(int Tick)
	{
		const int a = m_PortaSpeed >> 4;
		const int b = m_PortaSpeed & 0xF;

		if (Tick == 0)
		{
			if (a == 0xF)
				DoFinePorta(b);
			else if (a == 0xE)
				DoExtraFinePorta(b);
		}
		else if (a != 0xF && a != 0xE)
		{
			m_Period += m_PortaSpeed << 2;
			m_MixerChanges |= MOD_MIXERCHANGE_PERIOD;
		}
	}

	// ----------------------------------------------------------------
	// Function:	DoFinePorta
	// Description: N/A
	// ----------------------------------------------------------------
	void DoFinePorta(int Speed)
	{
		m_Period += Speed << 2;
		m_MixerChanges |= MOD_MIXERCHANGE_PERIOD;
	}

	// ----------------------------------------------------------------
	// Function:	DoExtraFinePorta
	// Description: N/A
	// ----------------------------------------------------------------
	void DoExtraFinePorta(int Speed)
	{
		m_Period += Speed;
		m_MixerChanges |= MOD_MIXERCHANGE_PERIOD;
	}

	// ----------------------------------------------------------------
	// Function:	InitTonePorta
	// Description: N/A
	// ----------------------------------------------------------------
	void InitTonePorta(int Period, uint8 Speed)
	{
		if (Period)
			m_TonePortaPeriod = Period;

		if (Speed)
			m_TonePortaSpeed = Speed;
	}

	// ----------------------------------------------------------------
	// Function:	DoTonePorta
	// Description: N/A
	// ----------------------------------------------------------------
	void DoTonePorta()
	{
		if (m_Period < m_TonePortaPeriod)
		{
			m_Period += m_TonePortaSpeed << 2;

			if (m_Period > m_TonePortaPeriod)
				m_Period = m_TonePortaPeriod;
		}
		else if (m_Period > m_TonePortaPeriod)
		{
			m_Period -= m_TonePortaSpeed << 2;

			if (m_Period < m_TonePortaPeriod)
				m_Period = m_TonePortaPeriod;
		}

		m_MixerChanges |= MOD_MIXERCHANGE_PERIOD;
	}

	// ----------------------------------------------------------------
	// Function:	InitVibrato
	// Description: N/A
	// ----------------------------------------------------------------
	void InitVibrato(int Speed, int Depth)
	{
		if (Speed)
		{
			m_VibratoSpeed = Speed;
			m_TremoloSpeed = Speed;
		}

		if (Depth)
		{
			m_VibratoDepth = Depth;
			m_TremoloDepth = Depth;
		}
	}

	// ----------------------------------------------------------------
	// Function:	DoVibrato
	// Description: N/A
	// ----------------------------------------------------------------
	void DoVibrato()
	{
		switch (m_WaveControl & 3)
		{
			case 0: // Sine
				SetPeriodAdd(m_VibratoDepth * g_MODTable_SinVibrato[m_VibratoPosition] >> 5);
				break;

			case 1: // Ramp down
				SetPeriodAdd(m_VibratoDepth * (m_VibratoPosition - 32) >> 2);
				break;

			case 2: // Square
				SetPeriodAdd(m_VibratoDepth * (m_VibratoPosition < 32 ? 8 : 0));
				break;

			case 3: // Random
				SetPeriodAdd(m_VibratoDepth * FRandom::ms_Global.RandomUInt32(8));
				break;
		}

		m_VibratoPosition = (m_VibratoPosition + m_VibratoSpeed) & 63;
	}

	// ----------------------------------------------------------------
	// Function:	DoFineVibrato
	// Description: N/A
	// ----------------------------------------------------------------
	void DoFineVibrato()
	{
		switch (m_WaveControl & 3)
		{
			case 0: // Sine
				SetPeriodAdd(m_VibratoDepth * g_MODTable_SinVibrato[m_VibratoPosition] >> 7);
				break;

			case 1: // Ramp down
				SetPeriodAdd(m_VibratoDepth * (m_VibratoPosition - 32) >> 4);
				break;

			case 2: // Square
				SetPeriodAdd(m_VibratoDepth * (m_VibratoPosition < 32 ? 2 : 0));

			case 3: // Random
				SetPeriodAdd(m_VibratoDepth * FRandom::ms_Global.RandomUInt32(2));
				break;
		}

		m_VibratoPosition = (m_VibratoPosition + m_VibratoSpeed) & 63;
	}

	// ----------------------------------------------------------------
	// Function:	InitTremolo
	// Description: N/A
	// ----------------------------------------------------------------
	void InitTremolo(int Speed, int Depth)
	{
		if (Speed)
			m_TremoloSpeed = Speed;

		if (Depth)
			m_TremoloDepth = Depth;
	}

	// ----------------------------------------------------------------
	// Function:	DoTremolo
	// Description: N/A
	// ----------------------------------------------------------------
	void DoTremolo()
	{
		switch ((m_WaveControl >> 4) & 3)
		{
			case 0: // Sine
				SetVolumeAdd(m_TremoloDepth * g_MODTable_SinVibrato[m_TremoloPosition] >> 7);
				break;

			case 1: // Ramp down
				SetVolumeAdd(m_TremoloDepth * (m_TremoloPosition - 32) >> 4);
				break;

			case 2: // Square
				// This seem to be unimplemented in ST3
				//SetVolumeAdd(m_TremoloDepth * (m_TremoloPosition < 32 ? -2 : 0));
				SetVolumeAdd(0);
				break;

			case 3: // Random
				SetVolumeAdd(-m_TremoloDepth * FRandom::ms_Global.RandomUInt32(2));
				break;
		}

		m_TremoloPosition = (m_TremoloPosition + m_TremoloSpeed) & 63;
	}

	// ----------------------------------------------------------------
	// Function:	InitTremor
	// Description: N/A
	// ----------------------------------------------------------------
	void InitTremor(int OnTime, int OffTime)
	{
		if (OnTime || OffTime)
		{
			m_TremorOn = OnTime;
			m_TremorOff = OffTime;
		}
	}

	// ----------------------------------------------------------------
	// Function:	DoTremor
	// Description: N/A
	// ----------------------------------------------------------------
	void DoTremor()
	{
		if (m_TremorTick == 0)
		{
			m_bMuted = false;
			FlagMixerChange(MOD_MIXERCHANGE_VOLUME);
		}
		else if (m_TremorTick == m_TremorOn)
		{
			m_bMuted = true;
			FlagMixerChange(MOD_MIXERCHANGE_VOLUME);
		}

		if (++m_TremorTick >= m_TremorOn + m_TremorOff)
			m_TremorTick = 0;
	}

	// ----------------------------------------------------------------
	// Function:	DoSampleOffset
	// Description: N/A
	// ----------------------------------------------------------------
	void DoSampleOffset(int SampleOffset)
	{
		if (!m_pSample || m_Note.m_Note == -1)
			return;

		if (SampleOffset)
			m_SampleOffset = SampleOffset;

		// Stop if >= Loop End
		if (m_pSample->m_PlayMode != MOD_PLAYMODE_NORMAL)
		{
			while (m_SampleOffset >= m_pSample->m_LoopEnd)
				m_SampleOffset -= m_pSample->m_LoopEnd - m_pSample->m_LoopStart;

			m_SampleOffset = FClamp(m_SampleOffset, 0u, m_pSample->m_nSamples);
		}
		else if (m_SampleOffset >= m_pSample->m_nSamples)
		{
			StopVoice();
			return;
		}

		SetTrigPosition(m_SampleOffset);
	}

	// ----------------------------------------------------------------
	// Function:	InitRetrig
	// Description: N/A
	// ----------------------------------------------------------------
	void InitRetrig(int Vol, int Rate)
	{
		if (Vol)
			m_RetrigVol = Vol;

		if (Rate)
		{
			m_RetrigRate = Rate;
			m_RetrigTick = Rate;
		}

		DoRetrig();
	}

	// ----------------------------------------------------------------
	// Function:	DoRetrig
	// Description: N/A
	// ----------------------------------------------------------------
	void DoRetrig()
	{
		if (m_RetrigRate > 0 && ++m_RetrigTick >= m_RetrigRate)
		{
			m_RetrigTick = 0;

			if (IsPlaying() && !m_bKeyOff)
				RetrigVoice();

			if (m_RetrigVol)
			{
				int NewVolume = m_Volume;

				switch (m_RetrigVol)
				{
					case 1:
						NewVolume--;
						break;
					case 2:
						NewVolume -= 2;
						break;
					case 3:
						NewVolume -= 4;
						break;
					case 4:
						NewVolume -= 8;
						break;
					case 5:
						NewVolume -= 16;
						break;
					case 6:
						NewVolume = NewVolume * 2 / 3;
						break;
					case 7:
						NewVolume >>= 1;
						break;
					case 9:
						NewVolume++;
						break;
					case 0xA:
						NewVolume += 2;
						break;
					case 0xB:
						NewVolume += 4;
						break;
					case 0xC:
						NewVolume += 8;
						break;
					case 0xD:
						NewVolume += 16;
						break;
					case 0xE:
						NewVolume = NewVolume * 3 / 2;
						break;
					case 0xF:
						NewVolume <<= 1;
						break;
				};

				SetVolume(NewVolume);
			}
		}
	}

	// ----------------------------------------------------------------
	// Function:	DoNoteCut
	// Description: N/A
	// ----------------------------------------------------------------
	void DoNoteCut(int Delay, int CurrentTick)
	{
		if (CurrentTick == Delay)
			StopVoice();
	}

	// ----------------------------------------------------------------
	// Function:	DoNoteDelay
	// Description: N/A
	// ----------------------------------------------------------------
	void DoNoteDelay(FMODFlow* pFlow, int Delay)
	{
		if (pFlow->GetTick() == Delay)
		{
			m_Note.m_Effect = 0;
			m_Note.m_EffectParam = 0;
			OnProcessRow(pFlow, m_Note);
		}
	}

	// ----------------------------------------------------------------
	// Function:	DoPatternRepeat
	// Description: N/A
	// ----------------------------------------------------------------
	int DoPatternRepeat(FMODFlow* pFlow, int Count)
	{
		int RepeatPos = -1;

		if (Count == 0)
		{
			// Set start position
			m_PatternLoopStart = pFlow->GetRow();
		}
		else
		{
			// Set repeat count
			if (m_PatternLoopCount == -1)
				m_PatternLoopCount = Count;

			// Jump back
			if (m_PatternLoopCount > 0)
				RepeatPos = m_PatternLoopStart;

 			// End of repeat
 			if (--m_PatternLoopCount == -1)
 				m_PatternLoopStart = pFlow->GetRow()+1;
		}

		return RepeatPos;
	}

private:
	// Remember the unaltered period (no portamento, etc). Used for arpeggio
	int16	m_TrigPeriod;
	uint8	m_ArpeggioNotes;
	uint8	m_PortaSpeed;
	int16	m_TonePortaPeriod;
	uint8	m_TonePortaSpeed;
	uint8	m_VolumeSlideSpeed;
	uint8	m_VibratoSpeed;
	uint8	m_VibratoDepth;
	uint8	m_VibratoPosition;
	uint8	m_TremoloSpeed;
	uint8	m_TremoloDepth;
	uint8	m_TremoloPosition;
	uint8	m_WaveControl;
	uint32	m_SampleOffset;
	uint8	m_RetrigTick;
	uint8	m_RetrigRate;
	uint8	m_RetrigVol;
	uint8	m_TremorTick;
	uint8	m_TremorOn;
	uint8	m_TremorOff;
	uint8	m_0VolOptimization; // Counter
	bool	m_bKeyOff;

	// Pattern loop is global in ST3
	static int16 m_PatternLoopStart;
	static int16 m_PatternLoopCount;
};

#endif
