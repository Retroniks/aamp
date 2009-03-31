// ----------------------------------------------------------------
// File: protracker.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#ifndef MODULE_PROTRACKER
#define MODULE_PROTRACKER

#if defined MODULE_MOD || defined MODULE_MTM

#include "modtables.h"
#include "period.h"
#include "track.h"

using namespace NFramework;
using namespace NAudioKit;

// ProTracker
class CProTrackerTrack : public CTrack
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
		EFFECT_SET_PANNING_POSITION			= 0x8,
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
	// Function:	OnReset
	// Description: None
	// ----------------------------------------------------------------
	void OnReset()
	{
		m_TonePortaPeriod = 0;
		m_TonePortaSpeed = 0;
		m_VibratoPosition = 32;
		m_VibratoSpeed = 0;
		m_VibratoDepth = 0;
		m_TremoloPosition = 32;
		m_TremoloSpeed = 0;
		m_TremoloDepth = 0;
		m_WaveControl = 0;
		m_SampleOffset = 0;
		m_PatternRepeatStart = -1;
		m_PatternRepeatCount = -1;

		ResetInstrument();
	}

	// ----------------------------------------------------------------
	// Function:	IsTonePortamento
	// Description: None
	// ----------------------------------------------------------------
	bool IsTonePortamento() const
	{
		int c = m_Note.m_Effect;

		return c == EFFECT_TONE_PORTA || c == EFFECT_VOLSLIDE_TONE_PORTA;
	}

	// ----------------------------------------------------------------
	// Function:	IsNoteDelay
	// Description: None
	// ----------------------------------------------------------------
	bool IsNoteDelay() const
	{
		return m_Note.m_Effect == EFFECT_E_COMMANDS && m_Note.GetEffectParam0() == EFFECT_E_NOTE_DELAY && m_Note.GetEffectParam1() > 0;
	}

	// ----------------------------------------------------------------
	// Function:	GetFineTune
	// Description: None
	// ----------------------------------------------------------------
	int32 GetFineTune() const
	{
		// Set Finetune Command
		if (m_Note.m_Effect == EFFECT_E_COMMANDS && m_Note.GetEffectParam0() == EFFECT_E_SET_FINETUNE)
			return m_Note.GetEffectParam1();
		else if (m_pSample)
			return m_pSample->m_FineTune;
		
		return 0; // ?
	}

	// ----------------------------------------------------------------
	// Function:	ComputePeriod
	// Description: None
	// ----------------------------------------------------------------
	int ComputePeriod(int Note, int FineTune)
	{
		return AmigaPeriodTable[FineTune][Note];
	}

	// ----------------------------------------------------------------
	// Function:	ComputeFrequency
	// Description: None 
	// ----------------------------------------------------------------
	int ComputeFrequency(int Period)
	{
		return PAL_RATE / Period;
	}

	// ----------------------------------------------------------------
	// Function:	ComputeChannelVolume
	// Description: None 
	// ----------------------------------------------------------------
	int ComputeChannelVolume()
	{
		return Clamp(int(m_Volume) + int(m_VolumeAdd), 0, 64);
	}

	// ----------------------------------------------------------------
	// Function:	ComputeChannelPan
	// Description: None 
	// ----------------------------------------------------------------
	int ComputeChannelPan()
	{
		return m_Pan;
	}

	// ----------------------------------------------------------------
	// Function:	ResetPeriodAdd
	// Description: None
	// ----------------------------------------------------------------
	void ResetPeriodAdd()
	{
		// Reset if vibrato or arpeggio
		if (m_PrevEffect == EFFECT_VIBRATO && m_Note.m_Effect != EFFECT_VIBRATO)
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
	// Description: None
	// ----------------------------------------------------------------
	void ResetInstrument()
	{
		// Volume and Pan
		SetVolumeAdd(0);

		if (m_pSample)
		{
			SetVolume(m_pSample->m_Volume);
		}

		// FIXME: check this
		if (IsValidInstrument(m_iInstrument))
		{
			if (!IsTonePortamento() && m_Period > 0)
			{
				ReportChange(CHANGE_RETRIG);
			}
		}
		else
			StopSample();
	}

	// ----------------------------------------------------------------
	// Function:	HandleNewInstrument
	// Description: None
	// ----------------------------------------------------------------
	void HandleNewInstrument()
	{
		m_iInstrument = m_Note.m_iInstrument;

		if (IsValidInstrument(m_iInstrument))
		{
			m_pInstrument = &m_pModule->GetInstrumentRef(m_iInstrument);
			m_pSample = m_pInstrument->GetSamplePtr(0);
		}
		else
		{
			m_pInstrument = 0x0;
			m_pSample = 0x0;
		}
	}

	// ----------------------------------------------------------------
	// Function:	HandleNewNote
	// Description: None
	// ----------------------------------------------------------------
	int16 HandleNewNote()
	{
		m_NoteNumber = m_Note.m_Note;

		// Effects
		if ((m_WaveControl & 0xF) < 4)
			m_VibratoPosition = 32;

		if ((m_WaveControl >> 4) < 4)
			m_TremoloPosition = 32;

		// Period & Sample
		int16 Period = ComputePeriod(m_NoteNumber, GetFineTune());

		bool bPorta = IsTonePortamento();

		if (bPorta == false)
		{
			SetPeriod(Period);
			SetPeriodAdd(0);

			if (IsValidInstrument(m_iInstrument))
			{
				ReportChange(CHANGE_RETRIG);
			}
		}

		return Period;
	}

	// ----------------------------------------------------------------
	// Function:	HandleNote
	// Description: None
	// ----------------------------------------------------------------
	void HandleNote(const CModule::CNote &Note)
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

		// Reset instrument
		if (m_Note.m_iInstrument != -1)
			ResetInstrument();

		// Effects
		InitEffects(Period);
	}

	// ----------------------------------------------------------------
	// Function:	InitEffects
	// Description: Only on tick 0
	// ----------------------------------------------------------------
	void InitEffects(int Period)
	{
		ResetPeriodAdd();

		uint8 Effect		= m_Note.m_Effect;
		uint8 EffectParam	= m_Note.m_EffectParam;
		uint8 EffectParam0	= EffectParam >> 4;
		uint8 EffectParam1	= EffectParam & 0xF;

		if (Effect == 0 && EffectParam == 0)
			return;

		switch (m_Note.m_Effect)
		{
			case EFFECT_TONE_PORTA:
				InitTonePorta(Period, EffectParam);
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

			case EFFECT_SET_PANNING_POSITION:
				SetPan(EffectParam);
				break;

			case EFFECT_SAMPLE_OFFSET:
				DoSampleOffset(int32(EffectParam) << 8);
				break;

			case EFFECT_PATTERN_JUMP:
				SetPlayerPatternEffect(MOD_PATTERNEFFECT_JUMP);
				SetPlayerPatternEffectParam(EffectParam);
				break;

			case EFFECT_SET_VOLUME:
				SetVolume(EffectParam);
				SetVolumeAdd(0);
				break;

			case EFFECT_PATTERN_BREAK:
				SetPlayerPatternEffect(MOD_PATTERNEFFECT_BREAK);
				SetPlayerPatternEffectParam(EffectParam0 * 10 + EffectParam1);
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

					case EFFECT_E_SET_VIBRATO_CTRL:
						m_WaveControl &= 0xF0;
						m_WaveControl |= EffectParam1;
						break;

					case EFFECT_E_PATTERN_REPEAT:
					{
						int Ret;
						if ((Ret = DoPatternRepeat(EffectParam1)) != -1)
						{
							SetPlayerPatternEffect(MOD_PATTERNEFFECT_LOOP);
							SetPlayerPatternEffectParam(Ret);
						}
						break;
					}

					case EFFECT_E_SET_TREMOLO_CTRL:
						m_WaveControl &= 0x0F;
						m_WaveControl |= EffectParam1 << 4;
						break;

					case EFFECT_E_RETRIG:
						if (EffectParam1 == 0)
							ReportChange(CHANGE_RETRIG);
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
						SetPlayerPatternDelay(EffectParam1);
						break;
				}
				break;

			case EFFECT_SET_SPEED:
				/*if (EffectParam == 0)
					m_pPlayer->StopPlayback();
				else*/ if (EffectParam <= 0x1F)
					SetPlayerSpeed( Max(EffectParam, 1) );
				else
					SetPlayerBPM(EffectParam);
				break;
		}
	}

	// ----------------------------------------------------------------
	// Function:	UpdateEffects
	// Description: Only on tick > 0
	// ----------------------------------------------------------------
	void UpdateEffects(int Tick)
	{
		uint8 Effect		= m_Note.m_Effect;
		uint8 EffectParam	= m_Note.m_EffectParam;
		uint8 EffectParam0	= EffectParam >> 4;
		uint8 EffectParam1	= EffectParam & 0xF;

		if (Effect == 0 && EffectParam == 0)
			return;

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
				DoTonePorta();
				break;

			case EFFECT_VIBRATO:
				DoVibrato();
				break;

			case EFFECT_VOLSLIDE_TONE_PORTA:
				DoVolumeSlide(EffectParam0, EffectParam1);
				DoTonePorta();
				break;

			case EFFECT_VOLSLIDE_VIBRATO:
				DoVolumeSlide(EffectParam0, EffectParam1);
				DoVibrato();
				break;

			case EFFECT_TREMOLO:
				DoTremolo();
				break;

			case EFFECT_VOLUME_SLIDE:
				DoVolumeSlide(EffectParam0, EffectParam1);

			case EFFECT_E_COMMANDS:
				switch (EffectParam0)
				{
					case EFFECT_E_RETRIG:
						if (EffectParam1 && Tick % EffectParam1 == 0)
							ReportChange(CHANGE_RETRIG);
						break;

					case EFFECT_E_NOTE_CUT:
						DoNoteCut(EffectParam1, Tick);
						break;

					case EFFECT_E_NOTE_DELAY:
						if (EffectParam1 > 0)
							DoNoteDelay(EffectParam1, Tick);
						break;
				}
				break;
		}
	}

	// ----------------------------------------------------------------
	// Function:	DoVolumeSlide
	// Description: None
	// ----------------------------------------------------------------
	void DoVolumeSlide(int UpSpeed, int DownSpeed)
	{
		if (UpSpeed)
			SetVolume( m_Volume + UpSpeed );
		else
			SetVolume( m_Volume - DownSpeed );
	}

	// ----------------------------------------------------------------
	// Function:	DoPortaUp
	// Description: None
	// ----------------------------------------------------------------
	void DoPortaUp(int Speed)
	{
		if (m_Period == 0)
			return;

		m_Period -= Speed;

		if (m_Period < 1)
			m_Period = 1;

		m_Changes |= CHANGE_PERIOD;
	}

	// ----------------------------------------------------------------
	// Function:	DoPortaDown
	// Description: None
	// ----------------------------------------------------------------
	void DoPortaDown(int Speed)
	{
		if (m_Period == 0)
			return;

		m_Period += Speed;
		m_Changes |= CHANGE_PERIOD;
	}

	// ----------------------------------------------------------------
	// Function:	InitTonePorta
	// Description: None
	// ----------------------------------------------------------------
	void InitTonePorta(int Period, int Speed)
	{
		if (Period)
			m_TonePortaPeriod = Period;

		if (Speed)
			m_TonePortaSpeed = Speed;
	}

	// ----------------------------------------------------------------
	// Function:	DoTonePorta
	// Description: None
	// ----------------------------------------------------------------
	void DoTonePorta()
	{
		if (m_Period == 0)
			return;

		if (m_Period < m_TonePortaPeriod)
		{
			m_Period += m_TonePortaSpeed;

			if (m_Period > m_TonePortaPeriod)
				m_Period = m_TonePortaPeriod;
		}
		else if (m_Period > m_TonePortaPeriod)
		{
			m_Period -= m_TonePortaSpeed;

			if (m_Period < m_TonePortaPeriod)
				m_Period = m_TonePortaPeriod;

			if (m_Period < 1)
				m_Period = 1;
		}

		m_Changes |= CHANGE_PERIOD;
	}
	
	// ----------------------------------------------------------------
	// Function:	DoNoteCut
	// Description: None
	// ----------------------------------------------------------------
	void DoNoteCut(int Delay, int CurrentTick)
	{
		if (CurrentTick == Delay)
			SetVolume(0);
	}

	// ----------------------------------------------------------------
	// Function:	DoNoteDelay
	// Description: None
	// ----------------------------------------------------------------
	void DoNoteDelay(int Delay, int CurrentTick)
	{
		if (CurrentTick == Delay)
		{
			m_Note.m_Effect = 0;
			m_Note.m_EffectParam = 0;
			HandleNote(m_Note);
		}
	}

	// ----------------------------------------------------------------
	// Function:	DoArpeggio
	// Description: None
	// ----------------------------------------------------------------
	void DoArpeggio(int Tick)
	{
		if (!m_pSample)
			return;

		int Note0 = m_Note.GetEffectParam0();
		int Note1 = m_Note.GetEffectParam1();

		switch (Tick % 3)
		{
			case 0:
				SetPeriodAdd(0);
				break;

			case 1:
				SetPeriodAdd( RaiseAmigaPeriod(m_Period, Note0) - m_Period );
				break;

			case 2:
				SetPeriodAdd( RaiseAmigaPeriod(m_Period, Note1) - m_Period );
				break;
		}
	}


	// ----------------------------------------------------------------
	// Function:	InitVibrato
	// Description: None
	// ----------------------------------------------------------------
	void InitVibrato(int Speed, int Depth)
	{
		if (Speed)
			m_VibratoSpeed = Speed;

		if (Depth)
			m_VibratoDepth = Depth;
	}

	// ----------------------------------------------------------------
	// Function:	DoVibrato
	// Description: None
	// ----------------------------------------------------------------
	void DoVibrato()
	{
		switch (m_WaveControl & 3)
		{
			case 0: // Sine
				SetPeriodAdd(m_VibratoDepth * -SinVibratoTable[m_VibratoPosition] >> 7);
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
	// Description: None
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
	// Description: None
	// ----------------------------------------------------------------
	void DoTremolo()
	{
		switch ((m_WaveControl >> 4) & 3)
		{
			case 0: // Sine
				SetVolumeAdd(m_TremoloDepth * -SinVibratoTable[m_TremoloPosition] >> 6);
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
	// Description: None
	// ----------------------------------------------------------------
	void DoSampleOffset(int SampleOffset)
	{
		if (!m_pSample ||m_Note.m_Note == -1)
			return;

		if (SampleOffset)
			m_SampleOffset = SampleOffset;

		// Stop if >= Loop End
		if (m_pSample->m_PlayMode != MOD_PLAYMODE_NORMAL)
		{
			if (m_SampleOffset >= m_pSample->m_LoopEnd)
			{
				StopSample();
				return;
			}
		}

		// Stop if >= Data Length
		if (m_SampleOffset >= m_pSample->m_nSamples)
		{
			StopSample();
			return;
		}

		SetTrigPosition(m_SampleOffset);
	}

	// ----------------------------------------------------------------
	// Function:	DoPatternRepeat
	// Description: None
	// ----------------------------------------------------------------
	int DoPatternRepeat(int Count)
	{
		int Res = -1;

		if (Count == 0)
		{
			// Set start position
			m_PatternRepeatStart = GetPlayerCurrentRow();
		}
		else if (m_PatternRepeatStart != -1)
		{
			// Set repeat count
			if (m_PatternRepeatCount == -1)
				m_PatternRepeatCount = Count;

			// Jump back
			if (m_PatternRepeatCount > 0)
				Res = m_PatternRepeatStart;

			// End of repeat
			if (--m_PatternRepeatCount == -1)
				m_PatternRepeatStart = -1;
		}

		return Res;
	}

private:
	int16	m_TonePortaPeriod;
	uint8	m_TonePortaSpeed;
	uint8	m_VibratoSpeed;
	uint8	m_VibratoDepth;
	uint8	m_VibratoPosition;
	uint8	m_TremoloSpeed;
	uint8	m_TremoloDepth;
	uint8	m_TremoloPosition;
	uint8	m_WaveControl;
	uint32	m_SampleOffset;
};

#endif
#endif
