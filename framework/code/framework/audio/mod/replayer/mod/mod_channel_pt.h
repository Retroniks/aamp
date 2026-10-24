// ----------------------------------------------------------------
// File: mod_channel_pt.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/audio/mod/replayer/mod_channel.h>
#include <framework/audio/mod/replayer/mod_util.h>
#include "mod_sequencer_pt.h"

// ----------------------------------------------------------------
// Class:		FModuleChannel_PT
// Description:	ProTracker emulation that also plays older trackers once the MOD loader converts their effects
// ----------------------------------------------------------------
class FModuleChannel_PT : public FModuleChannel
{
public:
	static constexpr int PORTA_PERIOD_MIN	= 113;		// B-3
	static constexpr int PORTA_PERIOD_MAX	= 856;		// C-1
	static constexpr int NOTE_PT_MAX		= 47;		// B-3 in FModuleUtil::ms_aaMODPeriodTable

	// Song format flags
	enum
	{
		FLAG_NTSC_FREQUENCY					= F_BIT(0),
		FLAG_PORTA_LIMITS					= F_BIT(1),	// Portamento stops at the PT note range
		FLAG_PAULA_LIMITS					= F_BIT(2),	// Paula plays no higher than B-3
		FLAG_PT_SAMPLE_OFFSET				= F_BIT(3)	// ProTracker 9xx adds to the sample start that every trigger uses and only an instrument number resets
	};

	// Effects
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
		EFFECT_SET_SPEED					= 0xF
	};

	// Extended effects (Exy)
	enum
	{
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
	// Description:	N/A
	// ----------------------------------------------------------------
	explicit FModuleChannel_PT(FModuleSequencer_PT* pSequencer)
	{
		m_pSequencer = pSequencer;
	}

	// ----------------------------------------------------------------
	// Function:	ResetPattern
	// Description:	N/A
	// ----------------------------------------------------------------
	virtual void ResetPattern(FModuleState*) override
	{
	}

	// ----------------------------------------------------------------
	// Function:	GetPatternLoopState
	// Description:	N/A
	// ----------------------------------------------------------------
	virtual uint32 GetPatternLoopState() const override
	{
		return uint32(m_PatternRepeatStart) << 16 | uint16(m_PatternRepeatCount);
	}

	// ----------------------------------------------------------------
	// Function:	RetrigVoice
	// Description:	N/A
	// ----------------------------------------------------------------
	virtual void RetrigVoice() override
	{
		// PT starts a note, E9x and EDx at the sample start moved by 9xx
		if (HasSongFlag(FLAG_PT_SAMPLE_OFFSET))
			SetTrigPosition(m_SampleStart);

		FModuleChannel::RetrigVoice();
	}

	// ----------------------------------------------------------------
	// Function:	ProcessRow
	// Description:	N/A
	// ----------------------------------------------------------------
	virtual void ProcessRow(FModuleState* pState, const FModuleNote& Note) override
	{
		m_Note = Note;

		// PT sets the period and volume back on every row, so vibrato, arpeggio and tremolo never last into tick 0. The period stays on a row that keeps it
		if (!IsPeriodKept())
			SetPeriodAdd(0);

		SetVolumeAdd(0);

		// If note is delayed, nothing to do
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
		InitEffects(pState, NotePeriod);
	}

	// ----------------------------------------------------------------
	// Function:	HandleNewInstrument
	// Description:	N/A
	// ----------------------------------------------------------------
	void HandleNewInstrument()
	{
		m_iLastInstrument = m_Note.m_iInstrument;
		m_SampleStart = 0;

		if (IsValidInstrumentSample(m_iLastInstrument, 0))
			SetActiveInstrumentSample(m_iLastInstrument, 0);
		else
			ClearActiveInstrumentSample();
	}

	// ----------------------------------------------------------------
	// Function:	HandleNewNote
	// Description:	N/A
	// ----------------------------------------------------------------
	int HandleNewNote()
	{
		// Period & Sample
		const int NotePeriod = ComputeNotePeriod(m_Note.m_NoteNumber, GetFineTune());

		if (!IsTonePortamento())
		{
			// Retrig vibrato wave form
			if (!(m_VibratoControl & 4))
				m_VibratoPosition = 32;

			// Retrig tremolo wave form
			if (!(m_TremoloControl & 4))
				m_TremoloPosition = 32;

			SetPeriod(NotePeriod);

			if (IsValidInstrument(m_iLastInstrument))
				RetrigVoice();
		}

		return NotePeriod;
	}

	// ----------------------------------------------------------------
	// Function:	InitEffects
	// Description:	Only on tick 0
	// ----------------------------------------------------------------
	void InitEffects(FModuleState* pState, int NotePeriod)
	{
		const uint8 Effect = m_Note.m_Effect;
		const uint8 EffectParam = m_Note.m_EffectParam;
		const uint8 EffectParamX = EffectParam >> 4;
		const uint8 EffectParamY = EffectParam & 0xF;

		if (Effect == 0 && EffectParam == 0)
			return;

		switch (m_Note.m_Effect)
		{
			case EFFECT_TONE_PORTA:
				InitTonePorta(NotePeriod, EffectParam);
				break;

			case EFFECT_VOLSLIDE_TONE_PORTA:
				InitTonePorta(NotePeriod, 0);
				break;

			case EFFECT_VIBRATO:
				InitVibrato(EffectParamX, EffectParamY);
				break;

			case EFFECT_TREMOLO:
				InitTremolo(EffectParamX, EffectParamY);
				break;

			case EFFECT_SET_PANNING:
				if (EffectParam <= 0x80)
					SetPanning(EffectParam * 255 >> 7);
				break;

			case EFFECT_SAMPLE_OFFSET:
				if (HasSongFlag(FLAG_PT_SAMPLE_OFFSET))
					DoProTrackerSampleOffset(int32(EffectParam) << 8);
				else
					DoSampleOffset(int32(EffectParam) << 8);
				break;

			case EFFECT_PATTERN_JUMP:
				m_pSequencer->SetPatternJump(EffectParam);
				break;

			case EFFECT_SET_VOLUME:
				SetVolume(EffectParam);
				break;

			case EFFECT_PATTERN_BREAK:
				m_pSequencer->SetPatternBreak(EffectParamX * 10 + EffectParamY);
				break;

			case EFFECT_E_COMMANDS:
				switch (EffectParamX)
				{
					case EFFECT_E_FINE_PORTA_UP:
						DoPortaUp(EffectParamY);
						break;

					case EFFECT_E_FINE_PORTA_DOWN:
						DoPortaDown(EffectParamY);
						break;

					case EFFECT_E_SET_GLISSANDO_CTRL:
						m_GlissandoControl = EffectParamY;
						break;

					case EFFECT_E_SET_VIBRATO_CTRL:
						m_VibratoControl = EffectParamY;
						break;

					case EFFECT_E_PATTERN_REPEAT:
						DoPatternRepeat(pState, EffectParamY);
						break;

					case EFFECT_E_SET_TREMOLO_CTRL:
						m_TremoloControl = EffectParamY;
						break;

					case EFFECT_E_RETRIG:
						DoRetrig(EffectParamY, 0);
						break;

					case EFFECT_E_FINE_VOLSLIDE_UP:
						DoVolumeSlide(EffectParamY, 0);
						break;

					case EFFECT_E_FINE_VOLSLIDE_DOWN:
						DoVolumeSlide(0, EffectParamY);
						break;

					case EFFECT_E_NOTE_CUT:
						if (EffectParamY == 0)
							SetVolume(0);
						break;

					case EFFECT_E_PATTERN_DELAY:
						m_pSequencer->SetPatternDelay(EffectParamY);
						break;
				}
				break;

			case EFFECT_SET_SPEED:
				// PT ignores F00
				if (EffectParam == 0)
					break;
				if (EffectParam <= 0x1F)
					pState->SetSpeed(EffectParam);
				else
					pState->SetTempo(EffectParam);
				break;
		}
	}

	// ----------------------------------------------------------------
	// Function:	ProcessEffects
	// Description:	On tick > 0 and on tick 0 of a pattern delay repeat
	// ----------------------------------------------------------------
	virtual void ProcessEffects(FModuleState* pState) override
	{
		const uint8 Effect = m_Note.m_Effect;
		const uint8 EffectParam = m_Note.m_EffectParam;
		const uint8 EffectParamX = EffectParam >> 4;
		const uint8 EffectParamY = EffectParam & 0xF;

		if (Effect == 0 && EffectParam == 0)
			return;

		const int Tick = pState->GetTick();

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
				DoVolumeSlide(EffectParamX, EffectParamY);
				UpdateTonePorta();
				break;

			case EFFECT_VOLSLIDE_VIBRATO:
				DoVolumeSlide(EffectParamX, EffectParamY);
				UpdateVibrato();
				break;

			case EFFECT_TREMOLO:
				UpdateTremolo();
				break;

			case EFFECT_VOLUME_SLIDE:
				DoVolumeSlide(EffectParamX, EffectParamY);
				break;

			case EFFECT_E_COMMANDS:
				switch (EffectParamX)
				{
					// Tick 0 is a pattern delay repeat, where PT applies the fine slides again
					case EFFECT_E_FINE_PORTA_UP:
						if (Tick == 0)
							DoPortaUp(EffectParamY);
						break;

					case EFFECT_E_FINE_PORTA_DOWN:
						if (Tick == 0)
							DoPortaDown(EffectParamY);
						break;

					case EFFECT_E_FINE_VOLSLIDE_UP:
						if (Tick == 0)
							DoVolumeSlide(EffectParamY, 0);
						break;

					case EFFECT_E_FINE_VOLSLIDE_DOWN:
						if (Tick == 0)
							DoVolumeSlide(0, EffectParamY);
						break;

					case EFFECT_E_RETRIG:
						DoRetrig(EffectParamY, Tick);
						break;

					case EFFECT_E_NOTE_CUT:
						DoNoteCut(EffectParamY, Tick);
						break;

					case EFFECT_E_NOTE_DELAY:
						if (EffectParamY > 0)
							DoNoteDelay(pState, EffectParamY);
						break;
				}
				break;

			default:
				// PT sets the period back on the ticks after tick 0 for effects without their own period
				SetPeriodAdd(0);
				break;
		}
	}

	// ----------------------------------------------------------------
	// Function:	ComputeFinalVolume
	// Description:	N/A
	// ----------------------------------------------------------------
	virtual void ComputeFinalVolume(int& rVolumeL, int& rVolumeR) const override
	{
		const int FinalVolume = FClamp(GetVolume() + GetVolumeAdd(), 0, 64) << 6;
		const int FinalPanning = GetPanning();
		const int FinalPanning64 = FinalPanning * 128 / 255 - 64; // Convert 0 - 255 to -64 - 64;

		rVolumeL = FinalVolume * (64 - FinalPanning64) >> 6;
		rVolumeR = FinalVolume * (64 + FinalPanning64) >> 6;
	}

	// ----------------------------------------------------------------
	// Function:	ComputeFinalFrequency
	// Description:	N/A
	// ----------------------------------------------------------------
	virtual int ComputeFinalFrequency() const override
	{
		const int Period = ComputeFinalPeriod();

		if (HasSongFlag(FLAG_NTSC_FREQUENCY))
			return 3579545 / Period;
		else
			return 3546895 / Period;
	}

	// ----------------------------------------------------------------
	// Function:	ComputeFinalPeriod
	// Description:	N/A
	// ----------------------------------------------------------------
	int ComputeFinalPeriod() const
	{
		// Paula plays periods below 113 at 113, which cuts off vibrato and arpeggio above B-3 and a B-3 with positive finetune. A note above B-3 from another tracker plays on
		if (HasSongFlag(FLAG_PAULA_LIMITS) && GetPeriod() >= FModuleUtil::ms_aaMODPeriodTable[GetFineTune()][NOTE_PT_MAX])
			return FMax(GetPeriod() + GetPeriodAdd(), PORTA_PERIOD_MIN);

		return FMax(1, GetPeriod() + GetPeriodAdd());
	}

	// ----------------------------------------------------------------
	// Function:	ComputeNotePeriod
	// Description:	N/A
	// ----------------------------------------------------------------
	int ComputeNotePeriod(int Note, int FineTune) const
	{
		return FModuleUtil::ms_aaMODPeriodTable[FineTune][Note];
	}

	// ----------------------------------------------------------------
	// Function:	ComputeArpeggioPeriod
	// Description:	Period of the note a number of notes above the current period
	// ----------------------------------------------------------------
	int ComputeArpeggioPeriod(int nNotes) const
	{
		// PT finds the first note at or below the period in the period table and steps up from it
		const int16* aPeriods = FModuleUtil::ms_aaMODPeriodTable[GetFineTune()];
		const int nPeriods = F_ARRAY_LENGTH(FModuleUtil::ms_aaMODPeriodTable[0]);

		int iNote = 0;
		while (iNote < nPeriods - 1 && GetPeriod() < aPeriods[iNote])
			iNote++;

		return aPeriods[FMin(iNote + nNotes, nPeriods - 1)];
	}

	// ----------------------------------------------------------------
	// Function:	ResetInstrument
	// Description:	N/A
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
	// Description:	N/A
	// ----------------------------------------------------------------
	void RaisePeriod(int Delta)
	{
		F_ASSERT(Delta >= 0);
		SetPeriod(GetPeriod() + Delta);
	}

	// ----------------------------------------------------------------
	// Function:	LowerPeriod
	// Description:	N/A
	// ----------------------------------------------------------------
	void LowerPeriod(int Delta)
	{
		F_ASSERT(Delta >= 0);
		SetPeriod(FMax(1, GetPeriod() - Delta));
	}

	// ----------------------------------------------------------------
	// Function:	DoVolumeSlide
	// Description:	N/A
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
	// Description:	N/A
	// ----------------------------------------------------------------
	void DoPortaUp(int Speed)
	{
		// PT sets the period on every slide, which ends a period kept by E1x
		SetPeriodAdd(0);

		if (GetPeriod() == 0)
			return;

		// PT stops at B-3 but a note above it from another tracker slides on
		if (HasSongFlag(FLAG_PORTA_LIMITS) && GetPeriod() >= PORTA_PERIOD_MIN)
			SetPeriod(FMax(GetPeriod() - Speed, PORTA_PERIOD_MIN));
		else
			LowerPeriod(Speed);
	}

	// ----------------------------------------------------------------
	// Function:	DoPortaDown
	// Description:	N/A
	// ----------------------------------------------------------------
	void DoPortaDown(int Speed)
	{
		// PT sets the period on every slide, which ends a period kept by E2x
		SetPeriodAdd(0);

		if (GetPeriod() == 0)
			return;

		// PT stops at C-1 but a note below it from another tracker slides on
		if (HasSongFlag(FLAG_PORTA_LIMITS) && GetPeriod() <= PORTA_PERIOD_MAX)
			SetPeriod(FMin(GetPeriod() + Speed, PORTA_PERIOD_MAX));
		else
			RaisePeriod(Speed);
	}

	// ----------------------------------------------------------------
	// Function:	InitTonePorta
	// Description:	N/A
	// ----------------------------------------------------------------
	void InitTonePorta(int NotePeriod, uint8 Speed)
	{
		if (NotePeriod)
			m_TonePortaPeriod = NotePeriod;

		if (Speed)
			m_TonePortaSpeed = Speed;
	}

	// ----------------------------------------------------------------
	// Function:	UpdateTonePorta
	// Description:	N/A
	// ----------------------------------------------------------------
	void UpdateTonePorta()
	{
		if (m_TonePortaPeriod == 0)
			return;

		if (GetPeriod() < m_TonePortaPeriod)
		{
			RaisePeriod(m_TonePortaSpeed);

			if (GetPeriod() < m_TonePortaPeriod)
				return;
		}
		else
		{
			LowerPeriod(m_TonePortaSpeed);

			if (GetPeriod() > m_TonePortaPeriod)
				return;
		}

		// PT forgets the target once it is reached, so a later 3xx without a note does nothing
		SetPeriod(m_TonePortaPeriod);
		m_TonePortaPeriod = 0;
	}

	// ----------------------------------------------------------------
	// Function:	DoRetrig
	// Description:	N/A
	// ----------------------------------------------------------------
	void DoRetrig(int Interval, int Tick)
	{
		// PT retriggers on every multiple of the interval except tick 0 of a row with a note, which already triggered
		if (Interval > 0 && Tick % Interval == 0 && (Tick > 0 || m_Note.m_NoteNumber == -1))
		{
			// PT sets the period on a retrigger, which ends a period kept by E9x
			SetPeriodAdd(0);
			RetrigVoice();
		}
	}

	// ----------------------------------------------------------------
	// Function:	DoNoteCut
	// Description:	N/A
	// ----------------------------------------------------------------
	void DoNoteCut(int Delay, int CurrentTick)
	{
		if (CurrentTick == Delay)
			SetVolume(0);
	}

	// ----------------------------------------------------------------
	// Function:	DoNoteDelay
	// Description:	N/A
	// ----------------------------------------------------------------
	void DoNoteDelay(FModuleState* pState, int Delay)
	{
		if (pState->GetTick() == Delay)
		{
			m_Note.m_Effect = 0;
			m_Note.m_EffectParam = 0;
			ProcessRow(pState, m_Note);
		}
	}

	// ----------------------------------------------------------------
	// Function:	DoArpeggio
	// Description:	N/A
	// ----------------------------------------------------------------
	void DoArpeggio(int Tick)
	{
		if (!GetActiveSample())
			return;

		const int Note0 = m_Note.GetEffectParamX();
		const int Note1 = m_Note.GetEffectParamY();

		switch (Tick % 3)
		{
			case 0:
				SetPeriodAdd(0);
				break;

			case 1:
				SetPeriodAdd(ComputeArpeggioPeriod(Note0) - GetPeriod());
				break;

			case 2:
				SetPeriodAdd(ComputeArpeggioPeriod(Note1) - GetPeriod());
				break;
		}
	}

	// ----------------------------------------------------------------
	// Function:	InitVibrato
	// Description:	N/A
	// ----------------------------------------------------------------
	void InitVibrato(uint8 Speed, uint8 Depth)
	{
		if (Speed)
			m_VibratoSpeed = Speed;

		if (Depth)
			m_VibratoDepth = Depth;
	}

	// ----------------------------------------------------------------
	// Function:	UpdateVibrato
	// Description:	N/A
	// ----------------------------------------------------------------
	void UpdateVibrato()
	{
		// PT scales the magnitude of the wave and applies the sign afterwards
		const bool bNegative = m_VibratoPosition < 32;
		int Vibrato;
		switch (m_VibratoControl & 3)
		{
			case 0: // Sine
				Vibrato = FModuleUtil::ms_aVibratoSineTable[m_VibratoPosition & 31];
				break;

			case 1: // Ramp down
				Vibrato = (m_VibratoPosition & 31) << 3;
				if (bNegative)
					Vibrato = 255 - Vibrato;
				break;

			default: // Square
				Vibrato = 255;
				break;
		}

		Vibrato = Vibrato * m_VibratoDepth >> 7;
		SetPeriodAdd(bNegative ? -Vibrato : Vibrato);

		m_VibratoPosition = (m_VibratoPosition + m_VibratoSpeed) & 63;
	}

	// ----------------------------------------------------------------
	// Function:	InitTremolo
	// Description:	N/A
	// ----------------------------------------------------------------
	void InitTremolo(uint8 Speed, uint8 Depth)
	{
		if (Speed)
			m_TremoloSpeed = Speed;

		if (Depth)
			m_TremoloDepth = Depth;
	}

	// ----------------------------------------------------------------
	// Function:	UpdateTremolo
	// Description:	N/A
	// ----------------------------------------------------------------
	void UpdateTremolo()
	{
		// PT scales the magnitude of the wave and applies the sign afterwards
		const bool bNegative = m_TremoloPosition < 32;
		int Tremolo;
		switch (m_TremoloControl & 3)
		{
			case 0: // Sine
				Tremolo = FModuleUtil::ms_aVibratoSineTable[m_TremoloPosition & 31];
				break;

			case 1: // Ramp down
				// PT flips the ramp from the vibrato position, which is a bug that is not emulated
				Tremolo = (m_TremoloPosition & 31) << 3;
				if (bNegative)
					Tremolo = 255 - Tremolo;
				break;

			default: // Square
				Tremolo = 255;
				break;
		}

		Tremolo = Tremolo * m_TremoloDepth >> 6;
		SetVolumeAdd(bNegative ? -Tremolo : Tremolo);

		m_TremoloPosition = (m_TremoloPosition + m_TremoloSpeed) & 63;
	}

	// ----------------------------------------------------------------
	// Function:	DoSampleOffset
	// Description:	N/A
	// ----------------------------------------------------------------
	void DoSampleOffset(int SampleOffset)
	{
		if (!GetActiveSample() || m_Note.m_NoteNumber == -1)
			return;

		if (SampleOffset)
			m_SampleOffset = SampleOffset;

		// Stop if >= Loop End
		if (GetActiveSample()->m_LoopMode != FModuleWaveform::LLoopMode::NONE)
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
	// Function:	DoProTrackerSampleOffset
	// Description:	PT adds the offset to the sample start on every 9xx row
	// ----------------------------------------------------------------
	void DoProTrackerSampleOffset(int SampleOffset)
	{
		if (!GetActiveSample())
			return;

		if (SampleOffset)
			m_SampleOffset = SampleOffset;

		if (m_Note.m_NoteNumber == -1)
		{
			AddSampleOffset();
			return;
		}

		if (!AddSampleOffset())
		{
			StopVoice();
			return;
		}

		// PT adds the offset again after the note triggers, so the next trigger starts twice as far in
		SetTrigPosition(m_SampleStart);
		AddSampleOffset();
	}

	// ----------------------------------------------------------------
	// Function:	AddSampleOffset
	// Description:	Move the sample start by the offset if it stays before loop end or data length
	// ----------------------------------------------------------------
	bool AddSampleOffset()
	{
		const FModuleSample* pSample = GetActiveSample();
		const int32 End = pSample->m_LoopMode != FModuleWaveform::LLoopMode::NONE ? pSample->m_LoopEnd : pSample->m_nSamples;
		if (m_SampleStart + m_SampleOffset >= End)
			return false;

		m_SampleStart += m_SampleOffset;

		return true;
	}

	// ----------------------------------------------------------------
	// Function:	DoPatternRepeat
	// Description:	N/A
	// ----------------------------------------------------------------
	void DoPatternRepeat(FModuleState* pState, int Count)
	{
		if (Count == 0)
		{
			// Set start position
			m_PatternRepeatStart = pState->GetRow();
		}
		else
		{
			// Set repeat count
			if (m_PatternRepeatCount == -1)
				m_PatternRepeatCount = Count;

			// Jump back
			if (m_PatternRepeatCount > 0)
				m_pSequencer->SetPatternRepeatPos(m_PatternRepeatStart);

			// The start stays set after the loop ends as in PT
			--m_PatternRepeatCount;
		}
	}

	// ----------------------------------------------------------------
	// Function:	IsTonePortamento
	// Description:	N/A
	// ----------------------------------------------------------------
	bool IsTonePortamento() const
	{
		const int c = m_Note.m_Effect;

		return c == EFFECT_TONE_PORTA || c == EFFECT_VOLSLIDE_TONE_PORTA;
	}

	// ----------------------------------------------------------------
	// Function:	IsNoteDelay
	// Description:	N/A
	// ----------------------------------------------------------------
	bool IsNoteDelay() const
	{
		return m_Note.m_Effect == EFFECT_E_COMMANDS && m_Note.GetEffectParamX() == EFFECT_E_NOTE_DELAY && m_Note.GetEffectParamY() > 0;
	}

	// ----------------------------------------------------------------
	// Function:	IsPeriodKept
	// Description:	PT only sets the period on tick 0 for a note or an effect other than 9, B, C, D, E and F
	// ----------------------------------------------------------------
	bool IsPeriodKept() const
	{
		if (IsNoteDelay())
			return true;
		if (m_Note.m_NoteNumber != -1)
			return false;

		switch (m_Note.m_Effect)
		{
			case EFFECT_SAMPLE_OFFSET:
			case EFFECT_PATTERN_JUMP:
			case EFFECT_SET_VOLUME:
			case EFFECT_PATTERN_BREAK:
			case EFFECT_E_COMMANDS:
			case EFFECT_SET_SPEED:
				return true;
		}

		return false;
	}

	// ----------------------------------------------------------------
	// Function:	GetFineTune
	// Description:	N/A
	// ----------------------------------------------------------------
	int32 GetFineTune() const
	{
		// Set Finetune Command
		if (m_Note.m_Effect == EFFECT_E_COMMANDS && m_Note.GetEffectParamX() == EFFECT_E_SET_FINETUNE)
			return m_Note.GetEffectParamY();
		else if (GetActiveSample())
			return GetActiveSample()->m_FineTune;

		return 0; // ?
	}

private:
	// ----------------------------------------------------------------
	// Function:	GetSong
	// Description:	Returns the song, which is a PT song in the PT replayer
	// ----------------------------------------------------------------
	const FModuleSong_PT* GetSong() const
	{
		return m_pSequencer->GetSong();
	}

	// ----------------------------------------------------------------
	// Function:	HasSongFlag
	// Description:	N/A
	// ----------------------------------------------------------------
	bool HasSongFlag(int Flag) const
	{
		return GetSong()->HasFlag(Flag);
	}

private:
	FModuleSequencer_PT* m_pSequencer;	// Song flow shared by all channels
	int32 m_SampleOffset = 0;
	int32 m_SampleStart = 0;			// Sample start moved by 9xx with FLAG_PT_SAMPLE_OFFSET
	int32 m_PatternRepeatStart = 0;
	int32 m_PatternRepeatCount = -1;
	int32 m_TonePortaPeriod = 0;
	uint8 m_TonePortaSpeed = 0;
	uint8 m_GlissandoControl = 0;
	uint8 m_VibratoPosition = 32;
	uint8 m_VibratoControl = 0;
	uint8 m_VibratoSpeed = 0;
	uint8 m_VibratoDepth = 0;
	uint8 m_TremoloPosition = 32;
	uint8 m_TremoloControl = 0;
	uint8 m_TremoloSpeed = 0;
	uint8 m_TremoloDepth = 0;
};
