// ----------------------------------------------------------------
// File: mod_channel_st2.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <framework/audio/mod/replayer/mod_util.h>
#include "mod_channel_st2.h"

// Periods of octave 0, the higher octaves halve them. The last 4 are not notes
static constexpr uint16 ST2_PERIOD_TABLE[16] = { 17080, 16012, 15184, 14236, 13664, 12808, 12008, 11388, 10676, 10248, 9608, 9108, 0, 0, 0, 0 };
static constexpr int ST2_PERIOD_TABLE_SIZE = 80;
// ST2 is using the ProTracker vibrato table
static constexpr int ST2_VIBRATO_TABLE_SIZE = F_ARRAY_LENGTH(FModuleUtil::MOD_VIBRATO_SINE_TABLE);

// ----------------------------------------------------------------
// Function:	FModuleChannel_ST2
// Description:	N/A
// ----------------------------------------------------------------
FModuleChannel_ST2::FModuleChannel_ST2(FModuleSequencer_ST2* pSequencer)
{
	m_pSequencer = pSequencer;
}

// ----------------------------------------------------------------
// Function:	ProcessRow
// Description:	N/A
// ----------------------------------------------------------------
void FModuleChannel_ST2::ProcessRow(FModuleState*, const FModuleNote& Note)
{
	StepPosition();

	m_Note = NOTE_NONE;
	m_iSample = 0;
	m_VolumeColumn = NO_VOLUME;
	m_Effect = 0;
	m_Param = 0;

	if (Note.HasMask(FModuleNote::MASK_NOTE))
		m_Note = Note.m_NoteNumber == F_MOD_NOTE_CUT ? NOTE_OFF : uint8(Note.m_NoteNumber);
	if (Note.HasMask(FModuleNote::MASK_INSTRUMENT))
		m_iSample = uint8(Note.m_iInstrument);
	if (Note.HasMask(FModuleNote::MASK_VOLUME_COLUMN))
		m_VolumeColumn = Note.m_VolumeColumn;
	if (Note.HasMask(FModuleNote::MASK_EFFECT))
	{
		m_Effect = Note.m_Effect;
		m_Param = Note.m_EffectParam;
	}

	TriggerNote();

	// Tremor also runs on tick 0
	if (m_Effect == EFFECT_TREMOR)
		ProcessTickEffect();
}

// ----------------------------------------------------------------
// Function:	ProcessEffects
// Description:	N/A
// ----------------------------------------------------------------
void FModuleChannel_ST2::ProcessEffects(FModuleState*)
{
	StepPosition();
	ProcessTickEffect();
}

// ----------------------------------------------------------------
// Function:	ComputeFinalVolume
// Description:	A volume above the 65 rows of the ST2 volume table and a voice at rate 0 play nothing
// ----------------------------------------------------------------
void FModuleChannel_ST2::ComputeFinalVolume(int& rVolumeL, int& rVolumeR) const
{
	const int Volume = m_Rate > 0 && m_MixVolume <= MAX_VOLUME ? m_MixVolume : 0;

	rVolumeL = Volume << 6;
	rVolumeR = Volume << 6;
}

// ----------------------------------------------------------------
// Function:	GetTablePeriod
// Description:	N/A
// ----------------------------------------------------------------
uint16 FModuleChannel_ST2::GetTablePeriod(const int Position)
{
	uint16 Period = 0;

	// A note above octave 4 reads past the ST2 period table into the vibrato table
	if (Position >= 0 && Position < ST2_PERIOD_TABLE_SIZE)
		Period = ST2_PERIOD_TABLE[Position & 15] >> (Position >> 4);
	else if (Position >= ST2_PERIOD_TABLE_SIZE && Position < ST2_PERIOD_TABLE_SIZE + ST2_VIBRATO_TABLE_SIZE)
		Period = uint16(FModuleUtil::MOD_VIBRATO_SINE_TABLE[Position - ST2_PERIOD_TABLE_SIZE]);

	return Period;
}

// ----------------------------------------------------------------
// Function:	StepPosition
// Description:	A loop goes back by its length and the end of a sample without a loop holds the position there
// ----------------------------------------------------------------
void FModuleChannel_ST2::StepPosition()
{
	const uint64 End = uint64(m_LoopEnd) << 16;
	uint64 Position = m_Position;

	if (Position < End)
	{
		Position += (uint64(m_Rate) << 16) / uint32(FMax(int(m_pSequencer->GetPlayedTickRate()), 1));

		if (Position >= End)
		{
			if (m_LoopStart < m_LoopEnd)
				Position = (uint64(m_LoopStart) << 16) + (Position - End) % (uint64(m_LoopEnd - m_LoopStart) << 16);
			else
				Position = End;
		}
	}

	m_Position = uint32(Position);
}

// ----------------------------------------------------------------
// Function:	TriggerNote
// Description:	A tone portamento only sets the target, without the C2 rate
// ----------------------------------------------------------------
void FModuleChannel_ST2::TriggerNote()
{
	if (m_VolumeColumn != NO_VOLUME)
	{
		m_Volume = m_VolumeColumn;
		m_NoteVolume = m_VolumeColumn;
		SendVolume();
	}

	if (m_Effect == EFFECT_TONE_PORTA)
	{
		if (m_Note != NOTE_NONE)
			m_PortaTarget = GetTablePeriod(GetNotePosition());
	}
	else
	{
		if (m_iSample != 0)
			LoadSample();

		if (m_Note == NOTE_OFF)
		{
			m_Position = 0;
			m_LoopStart = FModuleSong_ST2::NO_LOOP;
			m_LoopEnd = 0;
			m_iVoiceSample = 0;
			StopVoice();
		}
		else if (m_Note != NOTE_NONE)
		{
			// ST2 stops at a C2 rate of 0 or a period above FFFFh
			const uint32 Period = uint32(GetTablePeriod(GetNotePosition())) * FModuleSong_ST2::C2_FREQUENCY / FMax(m_pSequencer->GetRowC2Frequency(), uint16(1));
			m_Period = uint16(FMin(Period, 0xFFFFu));
			m_PortaTarget = m_Period;
			m_Position = 0;
			SendPeriod();
			StartVoice();
		}
		else if (m_iSample != 0)
		{
			SwapSample();
		}

		ProcessRowEffect();
	}
}

// ----------------------------------------------------------------
// Function:	LoadSample
// Description:	The sample data and loop change without a note too
// ----------------------------------------------------------------
void FModuleChannel_ST2::LoadSample()
{
	const FModuleSong_ST2::LSampleHeader& Header = m_pSequencer->GetSong()->GetSampleHeader(m_iSample - 1);
	m_pSequencer->SetRowC2Frequency(Header.m_C2Frequency);

	if (m_VolumeColumn == NO_VOLUME)
	{
		m_Volume = Header.m_Volume;
		m_NoteVolume = Header.m_Volume;
		SendVolume();
	}

	m_iLoadedSample = m_iSample;
	m_LoopStart = Header.m_LoopStart;
	m_LoopEnd = Header.m_LoopEnd;
}

// ----------------------------------------------------------------
// Function:	SwapSample
// Description:	A looped sample that the position is past plays from its loop start
// ----------------------------------------------------------------
void FModuleChannel_ST2::SwapSample()
{
	if ((m_Position >> 16) >= m_LoopEnd && m_LoopStart < m_LoopEnd)
		m_Position = uint32(m_LoopStart) << 16 | (m_Position & 0xFFFF);

	if (m_iLoadedSample != m_iVoiceSample)
		StartVoice();
}

// ----------------------------------------------------------------
// Function:	StartVoice
// Description:	A sample that ST2 doesn't load or a position past the end plays nothing
// ----------------------------------------------------------------
void FModuleChannel_ST2::StartVoice()
{
	if (m_iLoadedSample != 0 && (m_Position >> 16) < m_LoopEnd && IsValidInstrumentSample(m_iLoadedSample - 1, 0))
	{
		SetActiveInstrumentSample(m_iLoadedSample - 1, 0);
		SetTrigPosition(int(m_Position >> 16));
		RetrigVoice();
		FlagMixerChange(F_MOD_MIXERCHANGE_PERIOD | F_MOD_MIXERCHANGE_VOLUME);
		m_iVoiceSample = m_iLoadedSample;
	}
	else
	{
		StopVoice();
		m_iVoiceSample = 0;
	}
}

// ----------------------------------------------------------------
// Function:	SendPeriod
// Description:	N/A
// ----------------------------------------------------------------
void FModuleChannel_ST2::SendPeriod()
{
	const uint32 Rate = m_Period >= PERIOD_LIMIT_MIN ? RATE_SCALE / m_Period : 0;
	if (Rate != m_Rate)
	{
		if ((Rate == 0) != (m_Rate == 0))
			FlagMixerChange(F_MOD_MIXERCHANGE_VOLUME);

		m_Rate = Rate;
		FlagMixerChange(F_MOD_MIXERCHANGE_PERIOD);
	}
}

// ----------------------------------------------------------------
// Function:	SendVolume
// Description:	ST2 scales the low byte of the volume by the global volume
// ----------------------------------------------------------------
void FModuleChannel_ST2::SendVolume()
{
	const uint16 MixVolume = uint16(m_Volume * GetSong()->GetInitialGlobalVolume() >> 6);
	if (MixVolume != m_MixVolume)
	{
		m_MixVolume = MixVolume;
		FlagMixerChange(F_MOD_MIXERCHANGE_VOLUME);
	}
}

// ----------------------------------------------------------------
// Function:	ProcessRowEffect
// Description:	N/A
// ----------------------------------------------------------------
void FModuleChannel_ST2::ProcessRowEffect()
{
	switch (m_Effect)
	{
		case EFFECT_SET_TEMPO:
			if (m_Param != 0)
				m_pSequencer->DoSetTempo(m_Param);
			break;
		case EFFECT_PATTERN_JUMP:
			m_pSequencer->DoPatternJump(m_Param);
			break;
		case EFFECT_PATTERN_BREAK:
			m_pSequencer->DoPatternBreak();
			break;
		default:
			break;
	}
}

// ----------------------------------------------------------------
// Function:	ProcessTickEffect
// Description:	The effects other than the slides and tremor reset the tremor. All but tone portamento and vibrato also reset the vibrato position
// ----------------------------------------------------------------
void FModuleChannel_ST2::ProcessTickEffect()
{
	switch (m_Effect)
	{
		case EFFECT_PORTA_DOWN:
			m_Period = uint16(m_Period + SLIDE_SCALE * m_Param);
			SendPeriod();
			break;
		case EFFECT_PORTA_UP:
			m_Period = uint16(m_Period - SLIDE_SCALE * m_Param);
			SendPeriod();
			break;
		case EFFECT_VOLUME_SLIDE:
			DoVolumeSlide();
			break;
		case EFFECT_TREMOR:
			DoTremor();
			break;
		default:
			m_TremorCounter = 0;
			m_bTremorOn = true;

			if (m_Effect == EFFECT_TONE_PORTA)
				DoTonePorta();
			else if (m_Effect == EFFECT_VIBRATO)
				DoVibrato();
			else
				m_VibratoPosition = 0;
			break;
	}
}

// ----------------------------------------------------------------
// Function:	DoVolumeSlide
// Description:	N/A
// ----------------------------------------------------------------
void FModuleChannel_ST2::DoVolumeSlide()
{
	if ((m_Param & 0xF) != 0)
	{
		m_Volume = uint8(FMax(m_Volume - (m_Param & 0xF), 0));
	}
	else
	{
		const int Volume = m_Volume + (m_Param >> 4);
		m_Volume = uint8(Volume > MAX_VOLUME ? MAX_VOLUME : Volume);
	}

	SendVolume();
}

// ----------------------------------------------------------------
// Function:	DoTonePorta
// Description:	The period wraps at 16 bits before it is compared
// ----------------------------------------------------------------
void FModuleChannel_ST2::DoTonePorta()
{
	if (m_Period != m_PortaTarget)
	{
		const uint16 Step = uint16(SLIDE_SCALE * m_Param);

		if (m_Period > m_PortaTarget)
		{
			m_Period = uint16(m_Period - Step);
			if (m_Period < m_PortaTarget)
				m_Period = m_PortaTarget;
		}
		else
		{
			m_Period = uint16(m_Period + Step);
			if (m_Period > m_PortaTarget)
				m_Period = m_PortaTarget;
		}

		SendPeriod();
	}
}

// ----------------------------------------------------------------
// Function:	DoVibrato
// Description:	N/A
// ----------------------------------------------------------------
void FModuleChannel_ST2::DoVibrato()
{
	const int Delta = FModuleUtil::MOD_VIBRATO_SINE_TABLE[m_VibratoPosition >> 1] * (m_Param & 0xF) >> 6;

	m_Period = uint16(m_PortaTarget + SLIDE_SCALE * Delta);
	SendPeriod();
	m_VibratoPosition = uint8((m_VibratoPosition + ((m_Param >> 4) << 1)) & 0x7E);
}

// ----------------------------------------------------------------
// Function:	DoTremor
// Description:	N/A
// ----------------------------------------------------------------
void FModuleChannel_ST2::DoTremor()
{
	if (m_TremorCounter != 0)
	{
		m_TremorCounter--;
	}
	else if (m_bTremorOn)
	{
		m_bTremorOn = false;
		m_Volume = 0;
		m_TremorCounter = m_Param & 0xF;
		SendVolume();
	}
	else
	{
		m_bTremorOn = true;
		m_Volume = m_NoteVolume;
		m_TremorCounter = m_Param >> 4;
		SendVolume();
	}
}
