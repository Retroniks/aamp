// ----------------------------------------------------------------
// File: mod_channel_pt.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#pragma once

#include "mod_channel.h"
#include "mod_util.h"

// ----------------------------------------------------------------
// Class:		FModuleChannel_PT
// Description: Pro Tracker emulation
// ----------------------------------------------------------------
class FModuleChannel_PT : public FModuleChannel
{
public:
	enum
	{
		EFFECT_ARPEGGIO						= 0x0,
		EFFECT_PORTA_UP						= 0x1,
		EFFECT_PORTA_DOWN					= 0x2,
		EFFECT_TONE_PORTA					= 0x3,
		EFFECT_VIBRATO						= 0x4,
		EFFECT_VOLSLIDE_TONE_PORTA			= 0x5,
		EFFECT_VOLSLIDE_VIBRATO				= 0x6,
		EFFECT_TREMOLO						= 0x7,
		EFFECT_SET_PANNING					= 0x8,
		EFFECT_SAMPLE_OFFSET				= 0x9,
		EFFECT_VOLUME_SLIDE					= 0xA,
		EFFECT_PATTERN_JUMP					= 0xB,
		EFFECT_SET_VOLUME					= 0xC,
		EFFECT_PATTERN_BREAK				= 0xD,
		EFFECT_E_COMMANDS					= 0xE,
		EFFECT_SET_SPEED					= 0xF,

		EFFECT_E_FINE_PORTA_UP				= 0x1,
		EFFECT_E_FINE_PORTA_DOWN			= 0x2,
		EFFECT_E_SET_GLISSANDO_CTRL			= 0x3,
		EFFECT_E_SET_VIBRATO_CTRL			= 0x4,
		EFFECT_E_SET_FINETUNE				= 0x5,
		EFFECT_E_PATTERN_REPEAT				= 0x6,
		EFFECT_E_SET_TREMOLO_CTRL			= 0x7,
		EFFECT_E_RETRIG						= 0x9,
		EFFECT_E_FINE_VOLSLIDE_UP			= 0xA,
		EFFECT_E_FINE_VOLSLIDE_DOWN			= 0xB,
		EFFECT_E_NOTE_CUT					= 0xC,
		EFFECT_E_NOTE_DELAY					= 0xD,
		EFFECT_E_PATTERN_DELAY				= 0xE
	};

	// ----------------------------------------------------------------
	// Function:	FModuleChannel_PT
	// Description: N/A
	// ----------------------------------------------------------------
	FModuleChannel_PT()
	{
		m_SampleOffset = 0;
		m_PatternRepeatStart = 0;
		m_PatternRepeatCount = -1;
		m_TonePortaPeriod = 0;
		m_TonePortaSpeed = 0;
		m_GlissandoControl = 0;
		m_VibratoPosition = 32;
		m_VibratoControl = 0;
		m_VibratoSpeed = 0;
		m_VibratoDepth = 0;
		m_TremoloPosition = 32;
		m_TremoloControl = 0;
		m_TremoloSpeed = 0;
		m_TremoloDepth = 0;

		ResetInstrument();
	}

	// ----------------------------------------------------------------
	// Function:	ResetPattern
	// Description: N/A
	// ----------------------------------------------------------------
	virtual void ResetPattern(FModuleFlowState*)
	{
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
			HandleNewInstrument();

		// Note number
		if (m_Note.m_NoteNumber != -1 && m_iLastInstrument != -1)
			NotePeriod = HandleNewNote();

		// Reset instrument
		if (m_Note.m_iInstrument != -1)
			ResetInstrument();

		// Effects
		InitEffects(pFlow, NotePeriod);
	}

	// ----------------------------------------------------------------
	// Function:	HandleNewInstrument
	// Description: N/A
	// ----------------------------------------------------------------
	void HandleNewInstrument()
	{
		m_iLastInstrument = m_Note.m_iInstrument;

		if (IsValidInstrument(m_iLastInstrument))
			SetActiveInstrumentSample(m_iLastInstrument, 0);
		else
			ClearActiveInstrumentSample();
	}

	// ----------------------------------------------------------------
	// Function:	HandleNewNote
	// Description: N/A
	// ----------------------------------------------------------------
	int HandleNewNote()
	{
		// Retrig vibrato wave form
		if (!(m_VibratoControl & 4))
			m_VibratoPosition = 32;

		// Retrig tremolo wave form
		if (!(m_TremoloControl & 4))
			m_TremoloPosition = 32;

		// Period & Sample
		const int NotePeriod = ComputeNotePeriod(m_Note.m_NoteNumber, GetFineTune());

		if (!IsTonePortamento())
		{
			SetPeriod(NotePeriod);
			SetPeriodAdd(0);

			if (IsValidInstrument(m_iLastInstrument))
				RetrigVoice();
		}

		return NotePeriod;
	}

	// ----------------------------------------------------------------
	// Function:	InitEffects
	// Description: Only on tick 0
	// ----------------------------------------------------------------
	void InitEffects(FModuleFlowState* pFlow, int NotePeriod)
	{
		ResetPeriodAdd();

		const uint8 Effect = m_Note.m_Effect;
		const uint8 EffectParam = m_Note.m_EffectParam;
		const uint8 EffectParam0 = EffectParam >> 4;
		const uint8 EffectParam1 = EffectParam & 0xF;

		if (Effect == 0 && EffectParam == 0)
			return;

		switch (m_Note.m_Effect)
		{
			case EFFECT_TONE_PORTA:
				InitTonePorta(NotePeriod, EffectParam);
				break;

			case EFFECT_VIBRATO:
				InitVibrato(EffectParam0, EffectParam1);
				break;

			case EFFECT_VOLSLIDE_TONE_PORTA:
			case EFFECT_VOLSLIDE_VIBRATO:
			case EFFECT_VOLUME_SLIDE:
				SetVolumeAdd(0);
				break;

			case EFFECT_TREMOLO:
				InitTremolo(EffectParam0, EffectParam1);
				break;

			case EFFECT_SET_PANNING:
				if (EffectParam <= 0x80)
					SetPanning(EffectParam * 255 >> 7);
				break;

			case EFFECT_SAMPLE_OFFSET:
				DoSampleOffset(int32(EffectParam) << 8);
				break;

			case EFFECT_PATTERN_JUMP:
				pFlow->SetPatternJump(EffectParam);
				break;

			case EFFECT_SET_VOLUME:
				SetVolume(EffectParam);
				SetVolumeAdd(0);
				break;

			case EFFECT_PATTERN_BREAK:
				pFlow->SetPatternBreak(EffectParam0 * 10 + EffectParam1);
				break;

			case EFFECT_E_COMMANDS:
				switch (EffectParam0)
				{
					case EFFECT_E_FINE_PORTA_UP:
						DoPortaUp(EffectParam1);
						break;

					case EFFECT_E_FINE_PORTA_DOWN:
						DoPortaDown(EffectParam1);
						break;

					case EFFECT_E_SET_GLISSANDO_CTRL:
						m_GlissandoControl = EffectParam1;
						break;

					case EFFECT_E_SET_VIBRATO_CTRL:
						m_VibratoControl = EffectParam1;
						break;

					case EFFECT_E_PATTERN_REPEAT:
					{
						const int RepeatPos = DoPatternRepeat(pFlow, EffectParam1);
						if (RepeatPos != -1)
						{
							pFlow->SetPatternRepeatPos(RepeatPos);
						}
						break;
					}

					case EFFECT_E_SET_TREMOLO_CTRL:
						m_TremoloControl = EffectParam1;
						break;

					case EFFECT_E_RETRIG:
						if (EffectParam1 == 0)
							RetrigVoice();
						break;

					case EFFECT_E_FINE_VOLSLIDE_UP:
						SetVolumeAdd(0);
						DoVolumeSlide(EffectParam1, 0);
						break;

					case EFFECT_E_FINE_VOLSLIDE_DOWN:
						SetVolumeAdd(0);
						DoVolumeSlide(0, EffectParam1);
						break;

					case EFFECT_E_NOTE_CUT:
						if (EffectParam1 == 0)
							SetVolume(0);
						break;

					case EFFECT_E_PATTERN_DELAY:
						pFlow->SetPatternDelay(EffectParam1);
						break;
				}
				break;

			case EFFECT_SET_SPEED:
				/*if (EffectParam == 0)
					m_pPlayer->StopPlayback();
				else*/ if (EffectParam <= 0x1F)
					pFlow->SetSpeed( FMax(EffectParam, 1) );
				else
					pFlow->SetTempo(EffectParam);
				break;
		}
	}

	// ----------------------------------------------------------------
	// Function:	ProcessEffects
	// Description: Only on tick > 0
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
			case EFFECT_ARPEGGIO:
				DoArpeggio(Tick);
				break;

			case EFFECT_PORTA_UP:
				DoPortaUp(EffectParam);
				break;

			case EFFECT_PORTA_DOWN:
				DoPortaDown(EffectParam);
				break;

			case EFFECT_TONE_PORTA:
				UpdateTonePorta();
				break;

			case EFFECT_VIBRATO:
				UpdateVibrato();
				break;

			case EFFECT_VOLSLIDE_TONE_PORTA:
				DoVolumeSlide(EffectParam0, EffectParam1);
				UpdateTonePorta();
				break;

			case EFFECT_VOLSLIDE_VIBRATO:
				DoVolumeSlide(EffectParam0, EffectParam1);
				UpdateVibrato();
				break;

			case EFFECT_TREMOLO:
				UpdateTremolo();
				break;

			case EFFECT_VOLUME_SLIDE:
				DoVolumeSlide(EffectParam0, EffectParam1);

			case EFFECT_E_COMMANDS:
				switch (EffectParam0)
				{
					case EFFECT_E_RETRIG:
						if (EffectParam1 && Tick % EffectParam1 == 0)
							RetrigVoice();
						break;

					case EFFECT_E_NOTE_CUT:
						DoNoteCut(EffectParam1, Tick);
						break;

					case EFFECT_E_NOTE_DELAY:
						if (EffectParam1 > 0)
							DoNoteDelay(pFlow, EffectParam1);
						break;
				}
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
	virtual int ComputeFinalPanning()	const override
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
		return 3546895 / Period;
	}

	// ----------------------------------------------------------------
	// Function:	ComputeFinalPeriod
	// Description: N/A
	// ----------------------------------------------------------------
	int ComputeFinalPeriod() const
	{
		return FMax(1, GetPeriod() + GetPeriodAdd());
	}

	// ----------------------------------------------------------------
	// Function:	ComputeNotePeriod
	// Description: N/A
	// ----------------------------------------------------------------
	int ComputeNotePeriod(int Note, int FineTune) const
	{
		return FModuleUtil::ms_aaMODPeriodTable[FineTune][Note];
	}

	// ----------------------------------------------------------------
	// Function:	ResetPeriodAdd
	// Description: N/A
	// ----------------------------------------------------------------
	void ResetPeriodAdd()
	{
		// Reset if previous effect was vibrato or arpeggio
		if ((m_PrevEffect == EFFECT_VIBRATO || m_PrevEffect == EFFECT_VOLSLIDE_VIBRATO) && m_Note.m_Effect != EFFECT_VIBRATO && m_Note.m_Effect != EFFECT_VOLSLIDE_VIBRATO)
			SetPeriodAdd(0);
		else if (m_Note.m_Effect == EFFECT_ARPEGGIO && m_Note.m_EffectParam != 0x0)
			SetPeriodAdd(0);
		else if (m_PrevEffect == EFFECT_ARPEGGIO && m_PrevEffectParam != 0x0 &&
				(m_Note.m_Effect != EFFECT_ARPEGGIO ||
				(m_Note.m_Effect == EFFECT_ARPEGGIO && m_Note.m_EffectParam == 0x0)))
			SetPeriodAdd(0);
	}

	// ----------------------------------------------------------------
	// Function:	ResetInstrument
	// Description: N/A
	// ----------------------------------------------------------------
	void ResetInstrument()
	{
		// Volume and Pan
		SetVolumeAdd(0);

		if (GetActiveSample())
			SetVolume(GetActiveSample()->m_Volume);

		if (!IsValidInstrument(m_iLastInstrument))
			StopVoice();
	}

	// ----------------------------------------------------------------
	// Function:	RaisePeriod
	// Description: N/A
	// ----------------------------------------------------------------
	void RaisePeriod(int Delta)
	{
		F_ASSERT(Delta >= 0);
		SetPeriod(GetPeriod() + Delta);
 	}

	// ----------------------------------------------------------------
	// Function:	LowerPeriod
	// Description: N/A
	// ----------------------------------------------------------------
	void LowerPeriod(int Delta)
	{
		F_ASSERT(Delta >= 0);
		SetPeriod(FMax(1, GetPeriod() - Delta));
 	}

	// ----------------------------------------------------------------
	// Function:	DoVolumeSlide
	// Description: N/A
	// ----------------------------------------------------------------
	void DoVolumeSlide(int UpSpeed, int DownSpeed)
	{
		if (UpSpeed)
			SetVolume(GetVolume() + UpSpeed);
		else
			SetVolume(GetVolume() - DownSpeed);
	}

	// ----------------------------------------------------------------
	// Function:	DoPortaUp
	// Description: N/A
	// ----------------------------------------------------------------
	void DoPortaUp(int Speed)
	{
		if (GetPeriod() == 0)
			return;

		LowerPeriod(Speed);
	}

	// ----------------------------------------------------------------
	// Function:	DoPortaDown
	// Description: N/A
	// ----------------------------------------------------------------
	void DoPortaDown(int Speed)
	{
		if (GetPeriod() == 0)
			return;

		RaisePeriod(Speed);
	}

	// ----------------------------------------------------------------
	// Function:	InitTonePorta
	// Description: N/A
	// ----------------------------------------------------------------
	void InitTonePorta(int NotePeriod, int Speed)
	{
		if (NotePeriod)
			m_TonePortaPeriod = NotePeriod;

		if (Speed)
			m_TonePortaSpeed = Speed;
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
			{
				RaisePeriod(m_TonePortaSpeed);

				if (GetPeriod() > m_TonePortaPeriod)
					SetPeriod(m_TonePortaPeriod);
			}
			else if (GetPeriod() > m_TonePortaPeriod)
			{
				LowerPeriod(m_TonePortaSpeed);

				if (GetPeriod() < m_TonePortaPeriod)
					SetPeriod(m_TonePortaPeriod);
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
			SetVolume(0);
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
	// Function:	DoArpeggio
	// Description: N/A
	// ----------------------------------------------------------------
	void DoArpeggio(int Tick)
	{
		if (!GetActiveSample())
			return;

		const int Note0 = m_Note.GetEffectParam0();
		const int Note1 = m_Note.GetEffectParam1();

		switch (Tick % 3)
		{
			case 0:
				SetPeriodAdd(0);
				break;

			case 1:
				SetPeriodAdd(FModuleUtil::RaiseAmigaPeriod(GetPeriod(), Note0) - GetPeriod());
				break;

			case 2:
				SetPeriodAdd(FModuleUtil::RaiseAmigaPeriod(GetPeriod(), Note1) - GetPeriod());
				break;
		}
	}

	// ----------------------------------------------------------------
	// Function:	InitVibrato
	// Description: N/A
	// ----------------------------------------------------------------
	void InitVibrato(int Speed, int Depth)
	{
		if (Speed)
			m_VibratoSpeed = Speed;

		if (Depth)
			m_VibratoDepth = Depth;
	}

	// ----------------------------------------------------------------
	// Function:	UpdateVibrato
	// Description: N/A
	// ----------------------------------------------------------------
	void UpdateVibrato()
	{
		switch (m_VibratoControl & 3)
		{
			case 0: // Sine
				SetPeriodAdd(m_VibratoDepth * -FModuleUtil::ms_aSinVibratoTable[m_VibratoPosition] >> 7);
				break;

			case 1: // Ramp down
				SetPeriodAdd(m_VibratoDepth * (m_VibratoPosition - 32) >> 4);
				break;

			case 2: // Square
			case 3:
				SetPeriodAdd(m_VibratoDepth * (m_VibratoPosition < 32 ? -2 : 2));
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
	// Function:	UpdateTremolo
	// Description: N/A
	// ----------------------------------------------------------------
	void UpdateTremolo()
	{
		switch (m_TremoloControl & 3)
		{
			case 0: // Sine
				SetVolumeAdd(m_TremoloDepth * -FModuleUtil::ms_aSinVibratoTable[m_TremoloPosition] >> 6);
				break;

			case 1: // Ramp down
				SetVolumeAdd(m_TremoloDepth * (m_TremoloPosition - 32) >> 3);
				break;

			case 2: // Square
			case 3:
				SetVolumeAdd(m_TremoloDepth * (m_TremoloPosition < 32 ? -4 : 4));
				break;
		}

		m_TremoloPosition = (m_TremoloPosition + m_TremoloSpeed) & 63;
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
			if (m_SampleOffset >= GetActiveSample()->m_LoopEnd)
			{
				StopVoice();
				return;
			}
		}

		// Stop if >= Data Length
		if (m_SampleOffset >= GetActiveSample()->m_nSamples)
		{
			StopVoice();
			return;
		}

		SetTrigPosition(m_SampleOffset);
	}

	// ----------------------------------------------------------------
	// Function:	DoPatternRepeat
	// Description: N/A
	// ----------------------------------------------------------------
	int DoPatternRepeat(FModuleFlowState* pFlow, int Count)
	{
		int RepeatPos = -1;

		if (Count == 0)
		{
			// Set start position
			m_PatternRepeatStart = pFlow->GetRow();
		}
		else
		{
			// Set repeat count
			if (m_PatternRepeatCount == -1)
				m_PatternRepeatCount = Count;

			// Jump back
			if (m_PatternRepeatCount > 0)
				RepeatPos = m_PatternRepeatStart;

			// End of repeat
			if (--m_PatternRepeatCount == -1)
				m_PatternRepeatStart = 0;
		}

		return RepeatPos;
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
		return m_Note.m_Effect == EFFECT_E_COMMANDS && m_Note.GetEffectParam0() == EFFECT_E_NOTE_DELAY && m_Note.GetEffectParam1() > 0;
	}

	// ----------------------------------------------------------------
	// Function:	GetFineTune
	// Description: N/A
	// ----------------------------------------------------------------
	int32 GetFineTune() const
	{
		// Set Finetune Command
		if (m_Note.m_Effect == EFFECT_E_COMMANDS && m_Note.GetEffectParam0() == EFFECT_E_SET_FINETUNE)
			return m_Note.GetEffectParam1();
		else if (GetActiveSample())
			return GetActiveSample()->m_FineTune;

		return 0; // ?
	}

private:
	uint32 m_SampleOffset;
	int16 m_PatternRepeatStart;
	int16 m_PatternRepeatCount;
	int16 m_TonePortaPeriod;
	uint8 m_TonePortaSpeed;
	uint8 m_GlissandoControl;
	uint8 m_VibratoPosition;
	uint8 m_VibratoControl;
	uint8 m_VibratoSpeed;
	uint8 m_VibratoDepth;
	uint8 m_TremoloPosition;
	uint8 m_TremoloControl;
	uint8 m_TremoloSpeed;
	uint8 m_TremoloDepth;
};
