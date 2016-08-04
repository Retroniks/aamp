// ----------------------------------------------------------------
// File: mod_channel_st3.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/random/random.h>
#include "mod_channel.h"
#include "mod_util.h"

// ----------------------------------------------------------------
// Class:		FModuleChannel_ST3
// Description: Scream Tracker 3 emulation
// ----------------------------------------------------------------
class FModuleChannel_ST3 : public FModuleChannel
{
public:
	enum
	{
		FLAG_0VOL_OPTIMIZATION				= F_BIT(3),
		FLAG_AMIGA_LIMITS					= F_BIT(4),
		FLAG_ST300_VOLUMESLIDES				= F_BIT(6),

		EFFECT_A_SET_SPEED					= 0x01, // Param memory = Immediate
		EFFECT_B_JUMP_TO_ORDER				= 0x02, // Param memory = Immediate
		EFFECT_C_PATTERN_BREAK				= 0x03, // Param memory = Immediate
		EFFECT_D_VOLUME_SLIDE				= 0x04, // Param memory = Last set
		EFFECT_E_PORTA_DOWN					= 0x05, // Param memory = Last set
		EFFECT_F_PORTA_UP					= 0x06, // Param memory = Last set
		EFFECT_G_TONE_PORTA					= 0x07, // Param memory = Tone portamento
		EFFECT_H_VIBRATO					= 0x08, // Param memory = Vibrato
		EFFECT_I_TREMOR						= 0x09, // Param memory = Last set
		EFFECT_J_ARPEGGIO					= 0x0A, // Param memory = Last set
		EFFECT_K_VOLSLIDE_VIBRATO			= 0x0B, // Param memory = Last set
		EFFECT_L_VOLSLIDE_TONE_PORTA		= 0x0C, // Param memory = Last set
		EFFECT_O_SAMPLE_OFFSET				= 0x0F, // Param memory = Sample offset
		EFFECT_Q_RETRIG						= 0x11, // Param memory = Last set
		EFFECT_R_TREMOLO					= 0x12,	// Param memory = Last set
		EFFECT_S_COMMANDS					= 0x13, // Param memory = Immediate
		EFFECT_T_SET_TEMPO					= 0x14, // Param memory = Immediate
		EFFECT_U_FINE_VIBRATO				= 0x15, // Param memory = Vibrato
		EFFECT_V_SET_GLOBAL_VOLUME			= 0x16, // Param memory = Immediate

		EFFECT_S_SET_GLISSANDO				= 0x01,
		EFFECT_S_SET_FINETUNE				= 0x02,
		EFFECT_S_SET_VIBRATO_WAVEFORM		= 0x03,
		EFFECT_S_SET_TREMOLO_WAVEFORM		= 0x04,
		EFFECT_S_SET_PANNING				= 0x08,
		EFFECT_S_PATTERN_LOOP				= 0x0B,
		EFFECT_S_NOTE_CUT					= 0x0C,
		EFFECT_S_NOTE_DELAY					= 0x0D,
		EFFECT_S_PATTERN_DELAY				= 0x0E,

		AMIGA_LIMIT_MIN						= 453,	// ComputeNotePeriod(12*6 - 1, 8363)
		AMIGA_LIMIT_MAX						= 3424,	// ComputeNotePeriod(12*3, 8363)
	};

	// ----------------------------------------------------------------
	// Function:	FModuleChannel_ST3
	// Description: N/A
	// ----------------------------------------------------------------
	FModuleChannel_ST3()
	{
		m_LastC4Frequency = 8363;
		m_SampleOffset = 0;
		m_TrigPeriod = -1;
		m_TonePortaPeriod = 0;
		m_TonePortaSpeed = 0;
		m_LastParam = 0;
		m_GlissandoPeriod = 0;
		m_GlissandoControl = 0;
		m_GlissandoCachedNote = 0;
		m_VibratoPosition = 0;
		m_VibratoControl = 0;
		m_VibratoParam = 0;
		m_TremoloControl = 0;
		m_RetrigTick = 0;
		m_TremorTick = 0;
		m_TremorOn = 0;
		m_0VolOptimization = 0;
		m_bKeyOff = false;
		m_bNoteCut = false;

		ResetPattern(nullptr);
		ResetInstrument();
	}

	// ----------------------------------------------------------------
	// Function:	ResetPattern
	// Description: N/A
	// ----------------------------------------------------------------
	virtual void ResetPattern(FModuleFlowState*) override
	{
		ms_PatternLoopStart = 0;
		ms_PatternLoopCount = -1;
		ms_DeferredPatternBreak = -1;
	}

	// ----------------------------------------------------------------
	// Function:	ProcessRow
	// Description: N/A
	// ----------------------------------------------------------------
	virtual void ProcessRow(FModuleFlowState* pFlow, const FModuleNote& Note) override
	{
		m_PrevEffect = m_Note.m_Effect;
		m_PrevEffectParam = m_Note.m_EffectParam;
		m_Note = Note;

		// If note is delayed, nothing to do
		// Note: Potential bug combined with m_PrevEffect
		if (IsNoteDelay())
			return;

		int NotePeriod = 0;

		// Instrument number
		if (m_Note.m_iInstrument != -1)
		{
			m_iLastInstrument = m_Note.m_iInstrument;

			if (IsValidInstrument(m_iLastInstrument))
			{
				SetActiveInstrumentSample(m_iLastInstrument, 0);
				ResetInstrument();
			}
		}

		// Note number
		if (m_Note.m_NoteNumber != -1)
			NotePeriod = HandleNewNote();

		// Effects
		InitEffects(pFlow, NotePeriod);
	}

	// ----------------------------------------------------------------
	// Function:	HandleNewNote
	// Description: N/A
	// ----------------------------------------------------------------
	int HandleNewNote()
	{
		m_bNoteCut = false;

		// Handle key off
		if (m_Note.m_NoteNumber == F_MOD_NOTE_KEY_OFF)
		{
			m_bKeyOff = true;
			m_TrigPeriod = m_TonePortaPeriod = ComputeNotePeriod(0, m_LastC4Frequency);

			ClearActiveInstrumentSample();
			StopVoice();

			return 0;
		}

		// Calculate period value from note number and C4 frequency
		const int NotePeriod = ComputeNotePeriod(m_Note.m_NoteNumber, m_LastC4Frequency);

		if (!GetPeriod() || !IsTonePortamento())
		{
			if (m_iLastInstrument != -1)
			{
				SetPeriodWithLimit(NotePeriod);
				if (!m_bKeyOff)
					RetrigVoice();
			}

			m_GlissandoCachedNote = m_Note.m_NoteNumber;
			m_TrigPeriod = NotePeriod;
			m_TonePortaPeriod = 0;
			m_VibratoPosition = 0;
		}

		return NotePeriod;
	}

	// ----------------------------------------------------------------
	// Function:	InitEffects
	// Description: N/A
	// ----------------------------------------------------------------
	void InitEffects(FModuleFlowState* pFlow, int NotePeriod)
	{
		const uint8 Effect = m_Note.m_Effect;
		const uint8 EffectParam = m_Note.m_EffectParam;
		const uint8 EffectParam0 = EffectParam >> 4;
		const uint8 EffectParam1 = EffectParam & 0xF;
		const uint8 VolumeColumn = m_Note.m_VolumeColumn;

		if (EffectParam)
			m_LastParam = EffectParam;
		if (VolumeColumn)
			SetVolume(VolumeColumn - 1); // Subtract 1 that was added in the loader to trigger a volume change

		ResetPeriodAdd(NotePeriod);

		if (Effect)
		{
			if (Effect == EFFECT_D_VOLUME_SLIDE)
			{
				m_RetrigTick = 0;
			}
			else
			{
				if (Effect != EFFECT_I_TREMOR)
				{
					m_TremorOn = 1;
					m_TremorTick = 0;
				}

				if (Effect != EFFECT_H_VIBRATO &&
					Effect != EFFECT_U_FINE_VIBRATO &&
					Effect != EFFECT_K_VOLSLIDE_VIBRATO &&
					Effect != EFFECT_R_TREMOLO)
				{
					m_VibratoPosition |= 0x40;
				}
			}
		}
		else
		{
			m_RetrigTick = 0;
		}

		// Resume voice after note cut
		if (m_bNoteCut)
		{
			switch (Effect)
			{
				case EFFECT_E_PORTA_DOWN:
				case EFFECT_F_PORTA_UP:
				case EFFECT_G_TONE_PORTA:
				case EFFECT_H_VIBRATO:
				case EFFECT_J_ARPEGGIO:
				case EFFECT_K_VOLSLIDE_VIBRATO:
				case EFFECT_L_VOLSLIDE_TONE_PORTA:
				case EFFECT_U_FINE_VIBRATO:
					ResumeVoice();
					m_bNoteCut = false;
			};
		}

		// Init effects
		switch (Effect)
		{
			case 0x0:
				break;

			case EFFECT_A_SET_SPEED:
				if (EffectParam > 0)
					pFlow->SetSpeed(EffectParam);
				break;

			case EFFECT_B_JUMP_TO_ORDER:
				pFlow->SetPatternJump(EffectParam);
				break;

			case EFFECT_C_PATTERN_BREAK:
				ms_DeferredPatternBreak = -1;
				if (EffectParam < 0x64)
				{
					const int Position = EffectParam0 * 10 + EffectParam1;
					if (ms_PatternLoopCount == -1)
						pFlow->SetPatternBreak(Position);
					else
						ms_DeferredPatternBreak = Position;
				}
				break;

			case EFFECT_K_VOLSLIDE_VIBRATO:
			case EFFECT_L_VOLSLIDE_TONE_PORTA:
			case EFFECT_D_VOLUME_SLIDE:
				InitVolumeSlide();
				break;

			case EFFECT_E_PORTA_DOWN:
				InitPortaDown();
				break;

			case EFFECT_F_PORTA_UP:
				InitPortaUp();
				break;

			case EFFECT_G_TONE_PORTA:
				InitTonePorta(NotePeriod, EffectParam);
				break;

			case EFFECT_H_VIBRATO:
				InitVibrato(EffectParam);
				break;

			case EFFECT_I_TREMOR:
				UpdateTremor();
				break;

			case EFFECT_J_ARPEGGIO:
				InitArpeggio();
				break;

			case EFFECT_O_SAMPLE_OFFSET:
				DoSampleOffset(int(EffectParam) << 8);
				break;

			case EFFECT_Q_RETRIG:
				UpdateRetrig();
				break;

			case EFFECT_S_COMMANDS:
			{
				switch (EffectParam0)
				{
					case EFFECT_S_SET_GLISSANDO:
						m_GlissandoControl = EffectParam1;
						FlagMixerChange(F_MOD_MIXERCHANGE_PERIOD);
						break;

					case EFFECT_S_SET_VIBRATO_WAVEFORM:
						m_VibratoControl = EffectParam1;
						break;

					case EFFECT_S_SET_TREMOLO_WAVEFORM:
						m_TremoloControl = EffectParam1;
						break;

					case EFFECT_S_SET_PANNING:
						SetPanning((EffectParam1 << 4) + 8);
						break;

					case EFFECT_S_PATTERN_LOOP:
						DoPatternRepeat(pFlow, EffectParam1);
						break;

					case EFFECT_S_PATTERN_DELAY:
						if (!pFlow->IsPatternDelay())
							pFlow->SetPatternDelay(EffectParam1);
						break;
				}

				break;
			}

			case EFFECT_T_SET_TEMPO:
				if (EffectParam > 0x20)
					pFlow->SetTempo(EffectParam);
				else
					pFlow->SetTempo(0x7D);
				break;

			case EFFECT_U_FINE_VIBRATO:
				InitVibrato(EffectParam);
				break;
		}

		// 0 Volume Optimization
		if (m_pSong->HasFormatFlag(FLAG_0VOL_OPTIMIZATION))
		{
			if (IsPlaying() && GetVolume() == 0)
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
	// Function:	ProcessEffects
	// Description: N/A
	// ----------------------------------------------------------------
	virtual void ProcessEffects(FModuleFlowState* pFlow) override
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

			case EFFECT_D_VOLUME_SLIDE:
				UpdateVolumeSlide(Tick);
				break;

			case EFFECT_E_PORTA_DOWN:
				UpdatePortaDown(Tick);
				break;

			case EFFECT_F_PORTA_UP:
				UpdatePortaUp(Tick);
				break;

			case EFFECT_G_TONE_PORTA:
				UpdateTonePorta();
				break;

			case EFFECT_H_VIBRATO:
				UpdateVibrato();
				break;

			case EFFECT_I_TREMOR:
				UpdateTremor();
				break;

			case EFFECT_J_ARPEGGIO:
				UpdateArpeggio(Tick);
				break;

			case EFFECT_K_VOLSLIDE_VIBRATO:
				if (UpdateVolumeSlide(Tick))
					UpdateVibrato();
				break;

			case EFFECT_L_VOLSLIDE_TONE_PORTA:
				if (UpdateVolumeSlide(Tick))
					UpdateTonePorta();
				break;

			case EFFECT_Q_RETRIG:
				UpdateRetrig();
				break;

			case EFFECT_R_TREMOLO:
				UpdateTremolo();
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

			case EFFECT_U_FINE_VIBRATO:
				UpdateFineVibrato();
				break;

			case EFFECT_V_SET_GLOBAL_VOLUME:
				if (Tick == 1)
					pFlow->SetGlobalVolume(EffectParam);
				break;
		}
	}

	// ----------------------------------------------------------------
	// Function:	ComputeFinalVolume
	// Description: N/A
	// ----------------------------------------------------------------
	virtual int ComputeFinalVolume() const override
	{
		return FClamp(GetVolume() + GetVolumeAdd(), 0, 64) << 6;
	}

	// ----------------------------------------------------------------
	// Function:	ComputeFinalPanning
	// Description: N/A
	// ----------------------------------------------------------------
	virtual int ComputeFinalPanning() const override
	{
		return GetPanning();
	}

	// ----------------------------------------------------------------
	// Function:	ComputeFinalFrequency
	// Description: N/A
	// ----------------------------------------------------------------
	virtual int ComputeFinalFrequency() const override
	{
		const int Period = ComputeFinalPeriod();

		// TODO: s3m.txt says 14317056
		return 1712*8363 / Period;
	}

	// ----------------------------------------------------------------
	// Function:	ComputeFinalPeriod
	// Description: N/A
	// ----------------------------------------------------------------
	int ComputeFinalPeriod() const
	{
		const bool bGlissando = m_GlissandoControl && IsTonePortamento();
		const int Period = (bGlissando ? m_GlissandoPeriod : GetPeriod()) + GetPeriodAdd();

		if (m_pSong->HasFormatFlag(FLAG_AMIGA_LIMITS))
			return FClamp(Period, AMIGA_LIMIT_MIN, AMIGA_LIMIT_MAX);
		else
			return FMax(64, Period);
	}
		
	// ----------------------------------------------------------------
	// Function:	ComputeNotePeriod
	// Description: N/A
	// ----------------------------------------------------------------
	int ComputeNotePeriod(int Note, int C4Frequency) const
	{
		return (8363 * 16 * FModuleUtil::ms_aS3MPeriodTable[Note % 12] >> (Note / 12)) / C4Frequency;
	}

	// ----------------------------------------------------------------
	// Function:	ResetPeriodAdd
	// Description: N/A
	// ----------------------------------------------------------------
	void ResetPeriodAdd(int NotePeriod)
	{
		const auto p = m_PrevEffect;
		const auto e = m_Note.m_Effect;

		// Portamento
		if ((e == EFFECT_E_PORTA_DOWN || e == EFFECT_F_PORTA_UP) && m_LastParam != 0xE0)
		{
			SetPeriodWithLimit(GetPeriod() + GetPeriodAdd());
			SetPeriodAdd(0);
		}

		// Tone portamento
		if (e == EFFECT_G_TONE_PORTA && NotePeriod > 0 && NotePeriod != GetPeriod())
		{
			SetPeriodAdd(0);
		}
		
		// Volume slide
		if (e == EFFECT_D_VOLUME_SLIDE || e == EFFECT_K_VOLSLIDE_VIBRATO || e == EFFECT_L_VOLSLIDE_TONE_PORTA)
		{
			if (IsMuted())
				SetVolume(0);
			else
				SetVolume(GetVolume() + GetVolumeAdd());

			SetVolumeAdd(0);

			if (e == EFFECT_D_VOLUME_SLIDE)
				SetPeriodAdd(0);
		}

		// No effect
		if (p != 0 && e == 0)
			SetPeriodAdd(0);
	}

	// ----------------------------------------------------------------
	// Function:	ResetInstrument
	// Description: N/A
	// ----------------------------------------------------------------
	void ResetInstrument()
	{
		SetMuted(false);
		SetVolumeAdd(0);

		if (GetActiveSample())
		{
			SetVolume(GetActiveSample()->m_Volume);
			m_LastC4Frequency = (uint16)GetActiveSample()->m_FineTune;
		}

		if (m_bKeyOff && GetPeriod() > 0)
			RetrigVoice();
		
		m_bKeyOff = false;
	}

	// ----------------------------------------------------------------
	// Function:	SetPeriodWithLimit
	// Description: N/A
	// ----------------------------------------------------------------
	void SetPeriodWithLimit(int Period)
	{
		if (Period > 0)
		{
			if (m_pSong->HasFormatFlag(FLAG_AMIGA_LIMITS))
				SetPeriod(FClamp(Period, AMIGA_LIMIT_MIN, AMIGA_LIMIT_MAX));
			else
				SetPeriod(Period);
		}
		else
		{
			SetPeriod(0);
			StopVoice();
		}
 	}

	// ----------------------------------------------------------------
	// Function:	RaisePeriod
	// Description: N/A
	// ----------------------------------------------------------------
	void RaisePeriod(int Delta)
	{
		F_ASSERT(Delta >= 0);
		SetPeriodWithLimit(GetPeriod() + Delta);
 	}

	// ----------------------------------------------------------------
	// Function:	LowerPeriod
	// Description: N/A
	// ----------------------------------------------------------------
	void LowerPeriod(int Delta)
	{
		F_ASSERT(Delta >= 0);
		SetPeriodWithLimit(GetPeriod() - Delta);
 	}

	// ----------------------------------------------------------------
	// Function:	InitArpeggio
	// Description: N/A
	// ----------------------------------------------------------------
	void InitArpeggio()
	{
		UpdateArpeggio(0);
	}

	// ----------------------------------------------------------------
	// Function:	UpdateArpeggio
	// Description: N/A
	// ----------------------------------------------------------------
	void UpdateArpeggio(int Tick)
	{
		if (!GetActiveSample())
			return;

		const int Note0 = m_LastParam >> 4;
		const int Note1 = m_LastParam & 0xF;

		switch (Tick % 3)
		{
			case 0:
				SetPeriodAdd(m_TrigPeriod - GetPeriod());
				break;

			case 1:
				SetPeriodAdd(FModuleUtil::RaiseAmigaPeriod(m_TrigPeriod, Note0) - GetPeriod());
				break;

			case 2:
				SetPeriodAdd(FModuleUtil::RaiseAmigaPeriod(m_TrigPeriod, Note1) - GetPeriod());
				break;
		}
	}

	// ----------------------------------------------------------------
	// Function:	InitVolumeSlide
	// Description: N/A
	// ----------------------------------------------------------------
	void InitVolumeSlide()
	{
		UpdateVolumeSlide(0);
	}

	// ----------------------------------------------------------------
	// Function:	UpdateVolumeSlide
	// Description: N/A
	// ----------------------------------------------------------------
	bool UpdateVolumeSlide(int Tick)
	{
		/*
		D11 = vol slide down by 1
		DFF = fine vol slide up by F
		DF0 = vol slide up by F
		D0F = vol slide down by F
		*/

		const int a = m_LastParam >> 4;
		const int b = m_LastParam & 0xF;

		const bool bFineVolSlideUp = a != 0x0 && b == 0xF;
		const bool bFineVolSlideDown = a == 0xF && b != 0x0;
		const bool bST300VolumeSlides = m_pSong->HasFormatFlag(FLAG_ST300_VOLUMESLIDES);

		if (bFineVolSlideUp || bFineVolSlideDown)
		{
			// Fine volume slides only on tick 0
			if (Tick > 0)
				return false;

			if (bFineVolSlideUp)
			{
				if (m_Note.m_Effect != EFFECT_K_VOLSLIDE_VIBRATO &&
					m_Note.m_Effect != EFFECT_L_VOLSLIDE_TONE_PORTA) // ST3 bug
				{
					SetVolume(GetVolume() + a);	// Fine Volume Slide Up
					return true;
				}
			}
			else if (bFineVolSlideDown)
			{
				if (m_Note.m_Effect != EFFECT_K_VOLSLIDE_VIBRATO &&
					m_Note.m_Effect != EFFECT_L_VOLSLIDE_TONE_PORTA) // ST3 bug
				{
					SetVolume(GetVolume() - b);	// Fine Volume Slide Down
					return true;
				}
			}
		}
		else if (Tick > 0 || bST300VolumeSlides)
		{
			// Standard volume slide
			if (b)
				SetVolume(GetVolume() - b);	// Volume Slide Down
			else if (a)
				SetVolume(GetVolume() + a);	// Volume Slide Up

			return true;
		}

		return false;
	}

	// ----------------------------------------------------------------
	// Function:	InitPortaUp
	// Description: N/A
	// ----------------------------------------------------------------
	void InitPortaUp()
	{
		UpdatePortaUp(0);
	}

	// ----------------------------------------------------------------
	// Function:	UpdatePortaUp
	// Description: N/A
	// ----------------------------------------------------------------
	void UpdatePortaUp(int Tick)
	{
		const int a = m_LastParam >> 4;
		const int b = m_LastParam & 0xF;

		if (Tick == 0)
		{
			if (a == 0xF)
				LowerPeriod(b << 2); // Fine portamento
			else if (a == 0xE)
				LowerPeriod(b); // Extra fine portamento
		}
		else if (a != 0xF && a != 0xE)
			LowerPeriod(m_LastParam << 2);
	}

	// ----------------------------------------------------------------
	// Function:	InitPortaDown
	// Description: N/A
	// ----------------------------------------------------------------
	void InitPortaDown()
	{
		UpdatePortaDown(0);
	}

	// ----------------------------------------------------------------
	// Function:	UpdatePortaDown
	// Description: N/A
	// ----------------------------------------------------------------
	void UpdatePortaDown(int Tick)
	{
		const int a = m_LastParam >> 4;
		const int b = m_LastParam & 0xF;

		if (Tick == 0)
		{
			if (a == 0xF)
				RaisePeriod(b << 2); // Fine portamento
			else if (a == 0xE)
				RaisePeriod(b); // Extra fine portamento
		}
		else if (a != 0xF && a != 0xE)
			RaisePeriod(m_LastParam << 2);
	}

	// ----------------------------------------------------------------
	// Function:	InitTonePorta
	// Description: N/A
	// ----------------------------------------------------------------
	void InitTonePorta(int NotePeriod, int Speed)
	{
		if (NotePeriod)
			m_TonePortaPeriod = NotePeriod;

		if (Speed && GetPeriod() > 0)
			m_TonePortaSpeed = Speed << 2;

		UpdateGlissando();
	}

	// ----------------------------------------------------------------
	// Function:	UpdateTonePorta
	// Description: N/A
	// ----------------------------------------------------------------
	void UpdateTonePorta()
	{
		if (m_TonePortaPeriod > 0)
		{
			if (GetPeriod() < m_TonePortaPeriod)
				SetPeriodWithLimit(FMin(m_TonePortaPeriod, GetPeriod() + m_TonePortaSpeed));
			else if (GetPeriod() > m_TonePortaPeriod)
				SetPeriodWithLimit(FMax(m_TonePortaPeriod, GetPeriod() - m_TonePortaSpeed));

			UpdateGlissando();
		}
	}

	// ----------------------------------------------------------------
	// Function:	UpdateGlissando
	// Description: N/A
	// ----------------------------------------------------------------
	void UpdateGlissando()
	{
		if (m_GlissandoControl)
		{
			const int Period = GetPeriod();

			// This can be a costly operation. Finds the note with the period closest to the current period.
			// Since glissando is literally never used I don't want to spend time on optimizing this.
			while (true)
			{
				const int NotePeriodHigh = ComputeNotePeriod(m_GlissandoCachedNote, m_LastC4Frequency);
				const int NotePeriodLow = ComputeNotePeriod(m_GlissandoCachedNote + 1, m_LastC4Frequency);

				if (Period >= NotePeriodLow && Period <= NotePeriodHigh)
				{
					// Pick the nearest of the two
					const int GlissandoPeriod = (Period - NotePeriodLow < NotePeriodHigh - Period) ? NotePeriodLow : NotePeriodHigh;
					if (m_GlissandoPeriod != GlissandoPeriod)
					{
						m_GlissandoPeriod = GlissandoPeriod;
						FlagMixerChange(F_MOD_MIXERCHANGE_PERIOD);
					}
					break;
				}

				// Try the next note
				m_GlissandoCachedNote += Period < NotePeriodHigh ? 1 : -1;
			}
		}
	}

	// ----------------------------------------------------------------
	// Function:	InitVibrato
	// Description: N/A
	// ----------------------------------------------------------------
	void InitVibrato(uint8 Param)
	{
		if (!Param)
			Param = m_VibratoParam;

		if (!(Param & 0xF0))
			Param = (m_VibratoParam & 0xF0) | (Param & 0x0F);

		m_VibratoParam = Param;
	}

	// ----------------------------------------------------------------
	// Function:	UpdateVibrato
	// Description: N/A
	// ----------------------------------------------------------------
	void UpdateVibrato()
	{
		if (GetPeriod() > 0)
		{
			const uint8 Speed = m_VibratoParam >> 4;
			const uint8 Depth = m_VibratoParam & 0xF;

			if (m_VibratoControl & 4)
				m_VibratoPosition &= 0x3F;
			else if (m_VibratoPosition & 0x40)
				m_VibratoPosition = 0;

			switch (m_VibratoControl & 3)
			{
				case 0: // Sine
					SetPeriodAdd(Depth * FModuleUtil::ms_aSinVibratoTable[m_VibratoPosition] >> 5);
					break;

				case 1: // Ramp down
					SetPeriodAdd(Depth * (m_VibratoPosition - 32) >> 2);
					break;

				case 2: // Square
					SetPeriodAdd(Depth * (m_VibratoPosition < 32 ? 8 : 0));
					break;

				case 3: // Random
					SetPeriodAdd(Depth * FRandom::ms_Global.RandomUInt32(8));
					break;
			}

			m_VibratoPosition = (m_VibratoPosition + Speed) & 0x3F;
		}
	}

	// ----------------------------------------------------------------
	// Function:	UpdateFineVibrato
	// Description: N/A
	// ----------------------------------------------------------------
	void UpdateFineVibrato()
	{
		if (GetPeriod() > 0)
		{
			const uint8 Speed = m_VibratoParam >> 4;
			const uint8 Depth = m_VibratoParam & 0xF;

			if (m_VibratoControl & 4)
				m_VibratoPosition &= 0x3F;
			else if (m_VibratoPosition & 0x40)
				m_VibratoPosition = 0;

			switch (m_VibratoControl & 3)
			{
				case 0: // Sine
					SetPeriodAdd(Depth * FModuleUtil::ms_aSinVibratoTable[m_VibratoPosition] >> 7);
					break;

				case 1: // Ramp down
					SetPeriodAdd(Depth * (m_VibratoPosition - 32) >> 4);
					break;

				case 2: // Square
					SetPeriodAdd(Depth * (m_VibratoPosition < 32 ? 2 : 0));

				case 3: // Random
					SetPeriodAdd(Depth * FRandom::ms_Global.RandomUInt32(2));
					break;
			}

			m_VibratoPosition = (m_VibratoPosition + Speed) & 0x3F;
		}
	}

	// ----------------------------------------------------------------
	// Function:	UpdateTremolo
	// Description: N/A
	// ----------------------------------------------------------------
	void UpdateTremolo()
	{
		if (GetVolume() > 0)
		{
			const int TremoloSpeed = m_LastParam >> 4;
			const int TremoloDepth = m_LastParam & 0xF;

			if (m_TremoloControl & 4)
				m_VibratoPosition &= 0x3F;
			else if (m_VibratoPosition & 0x40)
				m_VibratoPosition = 0;

			switch (m_TremoloControl & 3)
			{
				case 0: // Sine
					SetVolumeAdd(TremoloDepth * FModuleUtil::ms_aSinVibratoTable[m_VibratoPosition] >> 7);
					break;

				case 1: // Ramp down
					SetVolumeAdd(TremoloDepth * (m_VibratoPosition - 32) >> 4);
					break;

				case 2: // Square
					// This seem to be unimplemented in ST3
					//SetVolumeAdd(m_TremoloDepth * (m_VibratoPosition < 32 ? -2 : 0));
					SetVolumeAdd(0);
					break;

				case 3: // Random
					SetVolumeAdd(-TremoloDepth * FRandom::ms_Global.RandomUInt32(2));
					break;
			}

			m_VibratoPosition = (m_VibratoPosition + TremoloSpeed) & 0x3F;
		}
	}

	// ----------------------------------------------------------------
	// Function:	UpdateTremor
	// Description: N/A
	// ----------------------------------------------------------------
	void UpdateTremor()
	{
		if (m_TremorTick)
		{
			--m_TremorTick;
			return;
		}

		if (m_TremorOn)
		{
			m_TremorOn = 0;
			m_TremorTick = m_LastParam & 0xF;
			SetMuted(true);
		}
		else
		{
			m_TremorOn = 1;
			m_TremorTick = m_LastParam >> 4;
			SetMuted(false);
		}
	}

	// ----------------------------------------------------------------
	// Function:	DoSampleOffset
	// Description: N/A
	// ----------------------------------------------------------------
	void DoSampleOffset(int SampleOffset)
	{
		if (!GetActiveSample() || m_Note.m_NoteNumber == -1)
			return;

		if (SampleOffset)
			m_SampleOffset = SampleOffset;

		// Stop if >= Loop End
		if (GetActiveSample()->m_LoopMode != FWaveform::LOOP_NONE)
		{
			while (m_SampleOffset >= GetActiveSample()->m_LoopEnd)
				m_SampleOffset -= GetActiveSample()->m_LoopEnd - GetActiveSample()->m_LoopStart;

			m_SampleOffset = FClamp(m_SampleOffset, 0u, GetActiveSample()->m_nSamples);
		}
		else if (m_SampleOffset >= GetActiveSample()->m_nSamples)
		{
			StopVoice();
			return;
		}

		SetTrigPosition(m_SampleOffset);
	}

	// ----------------------------------------------------------------
	// Function:	UpdateRetrig
	// Description: N/A
	// ----------------------------------------------------------------
	void UpdateRetrig()
	{
		const int RetrigVol = m_LastParam >> 4;
		const int RetrigRate = m_LastParam & 0xF;

		if (!RetrigRate || m_RetrigTick < RetrigRate)
		{
			++m_RetrigTick;
			return;
		}

		m_RetrigTick = 1;

		if (IsPlaying() && !m_bKeyOff)
			RetrigVoice();

		if (RetrigVol)
		{
			int NewVolume = GetVolume();

			switch (RetrigVol)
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

	// ----------------------------------------------------------------
	// Function:	DoNoteCut
	// Description: N/A
	// ----------------------------------------------------------------
	void DoNoteCut(int Delay, int CurrentTick)
	{
		if (CurrentTick == Delay)
		{
			StopVoice();
			m_bNoteCut = true;
		}
	}

	// ----------------------------------------------------------------
	// Function:	DoNoteDelay
	// Description: N/A
	// ----------------------------------------------------------------
	void DoNoteDelay(FModuleFlowState* pFlow, int Delay)
	{
		if (pFlow->GetTick() == Delay)
		{
			m_Note.m_Effect = 0;
			m_Note.m_EffectParam = 0;
			ProcessRow(pFlow, m_Note);
		}
	}

	// ----------------------------------------------------------------
	// Function:	DoPatternRepeat
	// Description: N/A
	// ----------------------------------------------------------------
	void DoPatternRepeat(FModuleFlowState* pFlow, int Count)
	{
		if (Count == 0)
		{
			// Set start position
			ms_PatternLoopStart = pFlow->GetRow();
		}
		else
		{
			// Set repeat count
			if (ms_PatternLoopCount == -1)
				ms_PatternLoopCount = Count;

			// Jump back
			if (ms_PatternLoopCount > 0)
				pFlow->SetPatternRepeatPos(ms_PatternLoopStart);

 			// End of repeat
 			if (--ms_PatternLoopCount == -1)
			{
 				ms_PatternLoopStart = pFlow->GetRow() + 1;

				if (ms_DeferredPatternBreak != -1)
				{
					pFlow->SetPatternBreak(ms_DeferredPatternBreak);
					ms_DeferredPatternBreak = -1;
				}
			}
		}
	}

	// ----------------------------------------------------------------
	// Function:	IsTonePortamento
	// Description: N/A
	// ----------------------------------------------------------------
	bool IsTonePortamento() const
	{
		const int c = m_Note.m_Effect;
		return c == EFFECT_G_TONE_PORTA || c == EFFECT_L_VOLSLIDE_TONE_PORTA;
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
		return m_Note.m_NoteNumber == F_MOD_NOTE_KEY_OFF;
	}

private:
	int32 m_SampleOffset;
	uint16 m_LastC4Frequency;
	int16 m_TrigPeriod;
	int16 m_TonePortaPeriod;
	int16 m_TonePortaSpeed;
	int16 m_GlissandoPeriod;
	uint8 m_LastParam;
	uint8 m_GlissandoControl;
	uint8 m_GlissandoCachedNote;
	uint8 m_VibratoPosition;
	uint8 m_VibratoControl;
	uint8 m_VibratoParam;
	uint8 m_TremoloControl;
	uint8 m_RetrigTick;
	uint8 m_TremorTick;
	uint8 m_TremorOn;
	uint8 m_0VolOptimization; // Counter
	bool m_bKeyOff;
	bool m_bNoteCut;

	// Pattern loop is global in ST3
	static int16 ms_PatternLoopStart;
	static int16 ms_PatternLoopCount;
	static int16 ms_DeferredPatternBreak;
};
