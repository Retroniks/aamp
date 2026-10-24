// ----------------------------------------------------------------
// File: mod_channel_st3.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/audio/mod/replayer/mod_channel.h>
#include <framework/audio/mod/replayer/mod_util.h>
#include "mod_sequencer_st3.h"

// ----------------------------------------------------------------
// Class:		FModuleChannel_ST3
// Description:	Scream Tracker 3 emulation
// ----------------------------------------------------------------
class FModuleChannel_ST3 : public FModuleChannel
{
public:
	static constexpr int C4_FREQUENCY		= 8363;
	static constexpr int AMIGA_LIMIT_MIN	= 453;		// ComputeNotePeriod(12*6 - 1, C4_FREQUENCY)
	static constexpr int AMIGA_LIMIT_MAX	= 3424;		// ComputeNotePeriod(12*3, C4_FREQUENCY)
	static constexpr int PERIOD_LIMIT_MIN	= 64;
	static constexpr int PERIOD_LIMIT_MAX	= 32767;

	// Song format flags matching the S3M header flags
	enum
	{
		FLAG_ST2_VIBRATO					= F_BIT(0),
		FLAG_0VOL_OPTIMIZATION				= F_BIT(3),
		FLAG_AMIGA_LIMITS					= F_BIT(4),
		FLAG_ST300_VOLUMESLIDES				= F_BIT(6),
	};

	// Effects
	enum
	{
		EFFECT_A_SET_SPEED					= 0x01,		// Param memory = Immediate
		EFFECT_B_JUMP_TO_ORDER				= 0x02,		// Param memory = Immediate
		EFFECT_C_PATTERN_BREAK				= 0x03,		// Param memory = Immediate
		EFFECT_D_VOLUME_SLIDE				= 0x04,		// Param memory = Last set
		EFFECT_E_PORTA_DOWN					= 0x05,		// Param memory = Last set
		EFFECT_F_PORTA_UP					= 0x06,		// Param memory = Last set
		EFFECT_G_TONE_PORTA					= 0x07,		// Param memory = Tone portamento
		EFFECT_H_VIBRATO					= 0x08,		// Param memory = Vibrato
		EFFECT_I_TREMOR						= 0x09,		// Param memory = Last set
		EFFECT_J_ARPEGGIO					= 0x0A,		// Param memory = Last set
		EFFECT_K_VOLSLIDE_VIBRATO			= 0x0B,		// Param memory = Last set
		EFFECT_L_VOLSLIDE_TONE_PORTA		= 0x0C,		// Param memory = Last set
		EFFECT_O_SAMPLE_OFFSET				= 0x0F,		// Param memory = Sample offset
		EFFECT_Q_RETRIG						= 0x11,		// Param memory = Last set
		EFFECT_R_TREMOLO					= 0x12,		// Param memory = Last set
		EFFECT_S_COMMANDS					= 0x13,		// Param memory = Last set for S00
		EFFECT_T_SET_TEMPO					= 0x14,		// Param memory = Immediate
		EFFECT_U_FINE_VIBRATO				= 0x15,		// Param memory = Vibrato
		EFFECT_V_SET_GLOBAL_VOLUME			= 0x16,		// Param memory = Immediate
	};

	// Special effects (Sxy)
	enum
	{
		EFFECT_S_SET_GLISSANDO				= 0x01,
		EFFECT_S_SET_FINETUNE				= 0x02,
		EFFECT_S_SET_VIBRATO_WAVEFORM		= 0x03,
		EFFECT_S_SET_TREMOLO_WAVEFORM		= 0x04,
		EFFECT_S_SET_PANNING				= 0x08,
		EFFECT_S_STEREO_CONTROL				= 0x0A,
		EFFECT_S_PATTERN_LOOP				= 0x0B,
		EFFECT_S_NOTE_CUT					= 0x0C,
		EFFECT_S_NOTE_DELAY					= 0x0D,
		EFFECT_S_PATTERN_DELAY				= 0x0E,
	};

	// ----------------------------------------------------------------
	// Function:	FModuleChannel_ST3
	// Description:	N/A
	// ----------------------------------------------------------------
	explicit FModuleChannel_ST3(FModuleSequencer_ST3* pSequencer)
	{
		m_pSequencer = pSequencer;

		// ST3 limits every channel volume to 63, including the sample volume of 64
		SetVolumeMax(63);
	}

	// ----------------------------------------------------------------
	// Function:	ResetPattern
	// Description:	N/A
	// ----------------------------------------------------------------
	virtual void ResetPattern(FModuleState*) override
	{
		m_WaveformRandom = 0;
	}

	// ----------------------------------------------------------------
	// Function:	ProcessRow
	// Description:	N/A
	// ----------------------------------------------------------------
	virtual void ProcessRow(FModuleState* pState, const FModuleNote& Note) override
	{
		m_Note = Note;
		m_WaveformRandom = (((m_WaveformRandom * 0xCDEF) >> 16) + 0x1727) & 0x0000FFFF;

		// Arpeggio appears to play from the last note read
		if (m_Note.m_NoteNumber != -1)
			m_ArpeggioNote = uint8(m_Note.m_NoteNumber);

		// A delayed note waits but its effect is set up now
		if (m_Note.m_Effect != EFFECT_S_COMMANDS || m_Note.GetEffectParamX() != EFFECT_S_NOTE_DELAY)
			ProcessNote();

		// Effects
		InitEffects(pState);
	}

	// ----------------------------------------------------------------
	// Function:	ProcessNote
	// Description:	Plays the instrument, note and volume of the row
	// ----------------------------------------------------------------
	void ProcessNote()
	{
		if (IsAdlibChannel())
		{
			ProcessAdlibNote();
			return;
		}

		// New instrument
		if (m_Note.m_iInstrument != -1)
		{
			m_iLastInstrument = m_Note.m_iInstrument;

			// ST3 doesn't read an instrument number above 101 so it keeps the sample offset
			if (m_iLastInstrument < 101)
				m_SampleOffset = 0;

			if (IsValidInstrument(m_iLastInstrument))
			{
				SetActiveInstrumentSample(m_iLastInstrument, 0);
				ResetInstrument();
			}
			else if (m_iLastInstrument < GetSong()->GetNumInstruments() && GetSong()->GetInstrument(m_iLastInstrument).m_bAdlib)
			{
				m_iLastInstrument = -1;
			}
		}

		// ST3 ignores the note and volume until a sample instrument is set
		if (m_iLastInstrument == -1)
			return;

		// Sample offset is handled here
		if (m_Note.m_Effect == EFFECT_O_SAMPLE_OFFSET)
		{
			if (m_Note.m_EffectParam)
				m_SampleOffset00 = int(m_Note.m_EffectParam) << 8;

			m_SampleOffset = m_SampleOffset00;
		}

		// New note
		if (m_Note.m_NoteNumber != -1)
			HandleNewNote();

		// Volume
		if (m_Note.m_VolumeColumn)
		{
			UpdateVolume(m_Note.m_VolumeColumn - 1); // Subtract 1 that was added in the loader to trigger a volume change
			m_NoteVolume = uint8(GetVolume());
		}
	}

	// ----------------------------------------------------------------
	// Function:	ProcessAdlibNote
	// Description:	Plays the instrument, note and volume of the row on an AdLib channel
	// ----------------------------------------------------------------
	void ProcessAdlibNote()
	{
		// New instrument, which doesn't play the note again
		const int iInstrument = m_Note.m_iInstrument;
		if (iInstrument != -1 && iInstrument < 101)
		{
			// ST3 skips the note and volume of a row with an instrument that isn't a melody instrument
			if (iInstrument >= GetSong()->GetNumInstruments() || !GetSong()->GetInstrument(iInstrument).m_Adlib.m_bMelody)
				return;

			const FModuleAdlibInstrument& rAdlib = GetSong()->GetInstrument(iInstrument).m_Adlib;
			SwapActiveInstrument(iInstrument);

			// ST3 doesn't limit the volume of an AdLib instrument to 63, so a slide down from 64 starts at 63
			SetVolumeMax(64);
			UpdateVolume(rAdlib.m_Volume);
			SetVolumeMax(63);
			m_LastC4Frequency = rAdlib.m_C4Frequency > 999 ? rAdlib.m_C4Frequency : uint16(C4_FREQUENCY);
		}

		// New note, where ^^ keys the note off with a period of 0
		if (m_Note.m_NoteNumber != -1)
		{
			const bool bKeyOff = m_Note.m_NoteNumber == F_MOD_NOTE_KEY_OFF;
			const int NotePeriod = bKeyOff ? 0 : ComputeNotePeriod(m_Note.m_NoteNumber, m_LastC4Frequency);

			if (m_Note.m_Effect == EFFECT_G_TONE_PORTA)
			{
				// G moves the period to the note but not the pitch, so it plays on until the period is reset and never slides
				const int Period = GetCurrentPeriod();
				SetPeriod(NotePeriod);
				SetPeriodAdd(Period - NotePeriod);
			}
			else
			{
				SetPeriodAdd(0);
				SetPeriodWithLimit(NotePeriod);

				if (!bKeyOff)
					RetrigVoice();
			}

			m_TonePortaPeriod = uint16(NotePeriod);
		}

		// Volume
		if (m_Note.m_VolumeColumn)
		{
			UpdateVolume(m_Note.m_VolumeColumn - 1); // Subtract 1 that was added in the loader to trigger a volume change
			m_NoteVolume = uint8(GetVolume());
		}
	}

	// ----------------------------------------------------------------
	// Function:	HandleNewNote
	// Description:	N/A
	// ----------------------------------------------------------------
	void HandleNewNote()
	{
		// Handle key off
		if (m_Note.m_NoteNumber == F_MOD_NOTE_KEY_OFF)
		{
			m_bKeyOff = true;
			m_bNoteCut = false;
			m_bResumeFromStart = false;
			m_TonePortaPeriod = 0xFFFF;

			ClearActiveInstrumentSample();
			StopVoice();

			return;
		}

		// Calculate period value from note number and C4 frequency
		const int NotePeriod = ComputeNotePeriod(m_Note.m_NoteNumber, m_LastC4Frequency);

		if (GetPeriod() == 0 || !IsTonePortamento())
		{
			const bool bResume = IsTonePortamento() && (m_bNoteCut || IsPlaying());
			if (!bResume)
			{
				m_bNoteCut = false;
				m_bResumeFromStart = false;
			}

			if (m_iLastInstrument != -1)
			{
				SetPeriodWithLimit(NotePeriod);
				SetPeriodAdd(0);

				if (!m_bKeyOff && !m_bZeroVolumeCut && !bResume)
				{
					int SampleOffset = m_SampleOffset;
					bool bTriggerVoice = true;

					// Handle sample offset limits
					const FModuleSample* pSample = GetActiveSample();
					if (SampleOffset > 0 && pSample)
					{
						if (pSample->m_LoopMode != FModuleWaveform::LLoopMode::NONE && SampleOffset >= pSample->m_LoopEnd)
						{
							SampleOffset = pSample->m_LoopStart + (SampleOffset - pSample->m_LoopEnd) % (pSample->m_LoopEnd - pSample->m_LoopStart);
						}
						else if (SampleOffset >= pSample->m_nSamples)
						{
							StopVoice();
							bTriggerVoice = false;
						}
					}

					if (bTriggerVoice)
					{
						SetTrigPosition(SampleOffset);
						RetrigVoice();
					}
				}
			}

			m_VibratoPosition = 0;
		}

		m_TonePortaPeriod = uint16(NotePeriod);
	}

	// ----------------------------------------------------------------
	// Function:	InitEffects
	// Description:	N/A
	// ----------------------------------------------------------------
	void InitEffects(FModuleState* pState)
	{
		// Zero volume optimization stops the voice on the third row in a row without data at volume 0 and skips the row
		if (HasSongFlag(FLAG_0VOL_OPTIMIZATION))
		{
			if (m_Note.m_Effect || m_Note.m_NoteNumber != -1 || m_Note.m_iInstrument != -1 || m_Note.m_VolumeColumn || GetVolume() > 0)
			{
				m_ZeroVolumeRows = 3;
			}
			else if (m_ZeroVolumeRows > 0 && --m_ZeroVolumeRows == 0)
			{
				// An AdLib voice keeps playing and only the row is skipped
				if (IsAdlibChannel())
					return;

				StopVoice();
				m_bKeyOff = false;
				m_bNoteCut = false;
				m_bResumeFromStart = false;
				m_bZeroVolumeCut = true;
				return;
			}
		}

		const uint8 Effect = m_Note.m_Effect;

		if (m_Note.m_EffectParam)
			m_LastParam = m_Note.m_EffectParam;
		else if (Effect == EFFECT_S_COMMANDS)
			m_Note.m_EffectParam = m_LastParam; // S00 uses the last parameter

		const uint8 EffectParam = m_Note.m_EffectParam;
		const uint8 EffectParamX = EffectParam >> 4;
		const uint8 EffectParamY = EffectParam & 0xF;

		if (Effect)
		{
			if (Effect == EFFECT_D_VOLUME_SLIDE)
			{
				m_TickCounter = 0;
				ResetPeriodAdd();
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
			m_TickCounter = 0;
			ResetPeriodAdd();
		}

		// Init effects
		switch (Effect)
		{
			case 0x0:
				break;

			case EFFECT_A_SET_SPEED:
				if (EffectParam > 0)
					pState->SetSpeed(EffectParam);
				break;

			case EFFECT_B_JUMP_TO_ORDER:
				m_pSequencer->SetPatternJump(EffectParam);
				break;

			case EFFECT_C_PATTERN_BREAK:
				// Ignored unless both digits are decimal and the row is in the pattern
				if (EffectParamX <= 9 && EffectParamY <= 9 && EffectParam < 0x64)
					m_pSequencer->SetPatternBreak(EffectParamX * 10 + EffectParamY);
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

			case EFFECT_I_TREMOR:
				UpdateTremor();
				break;

			case EFFECT_J_ARPEGGIO:
				InitArpeggio();
				break;

			case EFFECT_Q_RETRIG:
				UpdateRetrig();
				break;

			case EFFECT_S_COMMANDS:
			{
				switch (EffectParamX)
				{
					case EFFECT_S_SET_GLISSANDO:
						m_GlissandoControl = EffectParamY;
						break;

					case EFFECT_S_SET_FINETUNE:
					{
						const int Period = FMin(GetCurrentPeriod(), PERIOD_LIMIT_MAX);
						SetPeriodAdd(0);
						SetPeriodWithLimit(Period);
						m_LastC4Frequency = FModuleUtil::ms_aS3MFinetuneFreqTable[EffectParamY];
						break;
					}

					case EFFECT_S_SET_VIBRATO_WAVEFORM:
						m_VibratoControl = EffectParamY;
						break;

					case EFFECT_S_SET_TREMOLO_WAVEFORM:
						m_TremoloControl = EffectParamY;
						break;

					case EFFECT_S_SET_PANNING:
						SetPanning((EffectParamY << 4) + 8);
						break;

					case EFFECT_S_STEREO_CONTROL:
						if (EffectParamY <= 7)
						{
							m_StereoControl = EffectParamY;
							FlagMixerChange(F_MOD_MIXERCHANGE_VOLUME);
						}
						break;

					case EFFECT_S_PATTERN_LOOP:
						m_pSequencer->DoPatternRepeat(EffectParamY);
						break;

					case EFFECT_S_NOTE_CUT:
					case EFFECT_S_NOTE_DELAY:
						m_TickCounter = EffectParamY;
						break;

					case EFFECT_S_PATTERN_DELAY:
						m_pSequencer->SetPatternDelay(EffectParamY);
						break;
				}

				break;
			}

			case EFFECT_T_SET_TEMPO:
				// Ignored on the SB when 0x20 or less
				if (EffectParam > 0x20)
					pState->SetTempo(EffectParam);
				break;
		}
	}

	// ----------------------------------------------------------------
	// Function:	ProcessEffects
	// Description:	N/A
	// ----------------------------------------------------------------
	virtual void ProcessEffects(FModuleState* pState) override
	{
		m_WaveformRandom = (((m_WaveformRandom * 0xCDEF) >> 16) + 0x1727) & 0x0000FFFF;

		const int Tick = pState->GetTick();

		// A pattern delay repeat sets up the effect of the row again without playing its note
		if (Tick == 0)
		{
			InitEffects(pState);
			return;
		}

		const uint8 Effect = m_Note.m_Effect;
		const uint8 EffectParam	 = m_Note.m_EffectParam;
		const uint8 EffectParamX = EffectParam >> 4;

		if (Effect == 0 && EffectParam == 0)
			return;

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
				UpdateVibratoParam();
				UpdateVibrato(false);
				break;

			case EFFECT_I_TREMOR:
				UpdateTremor();
				break;

			case EFFECT_J_ARPEGGIO:
				UpdateArpeggio(Tick);
				break;

			case EFFECT_K_VOLSLIDE_VIBRATO:
				if (UpdateVolumeSlide(Tick))
					UpdateVibrato(false);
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
				switch (EffectParamX)
				{
					case EFFECT_S_NOTE_CUT:
						DoNoteCut();
						break;

					case EFFECT_S_NOTE_DELAY:
						DoNoteDelay();
						break;
				}

				break;
			}

			case EFFECT_U_FINE_VIBRATO:
				UpdateVibratoParam();
				UpdateVibrato(true);
				break;

			case EFFECT_V_SET_GLOBAL_VOLUME:
				if (EffectParam <= 64)
					m_pSequencer->SetGlobalVolume(EffectParam);
				break;
		}
	}

	// ----------------------------------------------------------------
	// Function:	ComputeFinalVolume
	// Description:	N/A
	// ----------------------------------------------------------------
	virtual void ComputeFinalVolume(int& rVolumeL, int& rVolumeR) const override
	{
		// An AdLib voice plays at the channel volume without the global volume and pan
		if (IsAdlibChannel())
		{
			rVolumeL = GetVolume() << 7;
			rVolumeR = GetVolume() << 7;
			return;
		}

		// ST3 scales the volume by the global volume and rounds it down
		const int FinalVolume = (GetVolume() * m_GlobalVolume >> 6) << 6;

		// SAx moves the voice to the other side (SA1 and SA3) or to the centre (SA4 - SA7)
		int FinalPanning = GetPanning();
		if (m_StereoControl >= 4)
			FinalPanning = 128;
		else if (m_StereoControl & 1)
			FinalPanning = 256 - FinalPanning;

		const int FinalPanning64 = (FinalPanning * 128 / 255 - 64) * GetSong()->GetPanningSeparation() / 128; // Convert 0 - 255 to -64 - 64 and apply the pan separation

		rVolumeL = FinalVolume * (64 - FinalPanning64) >> 6;
		rVolumeR = FinalVolume * (64 + FinalPanning64) >> 6;
	}

	// ----------------------------------------------------------------
	// Function:	ComputeFinalFrequency
	// Description:	N/A
	// ----------------------------------------------------------------
	virtual int ComputeFinalFrequency() const override
	{
		return 14317056 / ComputeFinalPeriod();
	}

	// ----------------------------------------------------------------
	// Function:	HasFinalPeriod
	// Description:	N/A
	// ----------------------------------------------------------------
	virtual bool HasFinalPeriod() const override
	{
		return GetCurrentPeriod() != 0;
	}

	// ----------------------------------------------------------------
	// Function:	GetCurrentPeriod
	// Description:	N/A
	// ----------------------------------------------------------------
	int GetCurrentPeriod() const
	{
		// ST3 keeps the period in 16 bits, so a vibrato below 0 wraps to a period above the limit
		return (GetPeriod() + GetPeriodAdd()) & 0xFFFF;
	}

	// ----------------------------------------------------------------
	// Function:	ComputeFinalPeriod
	// Description:	N/A
	// ----------------------------------------------------------------
	int ComputeFinalPeriod() const
	{
		const int Period = GetCurrentPeriod();

		if (HasSongFlag(FLAG_AMIGA_LIMITS))
			return FClamp(Period, AMIGA_LIMIT_MIN, AMIGA_LIMIT_MAX);
		else
			return FClamp(Period, PERIOD_LIMIT_MIN, PERIOD_LIMIT_MAX);
	}

	// ----------------------------------------------------------------
	// Function:	ComputeNotePeriod
	// Description:	N/A
	// ----------------------------------------------------------------
	int ComputeNotePeriod(int Note, int C4Frequency) const
	{
		static constexpr uint8 aOctaveShift[15] = { 0, 1, 2, 3, 4, 5, 6, 7, 0, 5, 11, 17, 27, 0, 10 };
		F_ASSERT(Note >= 0 && Note < 180);

		// ST3 plays every note of a sample with C4 frequency 0 at the lowest pitch
		if (C4Frequency == 0)
			return PERIOD_LIMIT_MAX;

		// It would be more accurate to multiply with 8363 before shifting by octave. In ST3 high notes can play slightly sharp
		return FMin((16 * FModuleUtil::ms_aS3MPeriodTable[Note % 12] >> aOctaveShift[Note / 12]) * C4_FREQUENCY / C4Frequency, PERIOD_LIMIT_MAX);
	}

	// ----------------------------------------------------------------
	// Function:	ResetInstrument
	// Description:	N/A
	// ----------------------------------------------------------------
	void ResetInstrument()
	{
		if (GetActiveSample())
		{
			UpdateVolume(GetActiveSample()->m_Volume);
			m_NoteVolume = uint8(GetVolume());
			m_LastC4Frequency = uint16(GetActiveSample()->m_FineTune);
		}

		if (m_bKeyOff && GetPeriod() > 0)
			RetrigVoice();

		m_bKeyOff = false;
		m_bZeroVolumeCut = false;
	}

	// ----------------------------------------------------------------
	// Function:	UpdateVolume
	// Description:	Sets the volume, which is the only time a voice picks up the global volume
	// ----------------------------------------------------------------
	void UpdateVolume(int Volume)
	{
		SetVolume(Volume);

		const uint8 GlobalVolume = uint8(m_pSequencer->GetGlobalVolume());
		if (m_GlobalVolume != GlobalVolume)
		{
			m_GlobalVolume = GlobalVolume;
			FlagMixerChange(F_MOD_MIXERCHANGE_VOLUME);
		}
	}

	// ----------------------------------------------------------------
	// Function:	SetPeriodWithLimit
	// Description:	N/A
	// ----------------------------------------------------------------
	void SetPeriodWithLimit(int Period)
	{
		if (Period > 0)
		{
			// Without the Amiga limits a period above the limit is kept and plays at the limit
			if (HasSongFlag(FLAG_AMIGA_LIMITS))
				SetPeriod(FClamp(Period, AMIGA_LIMIT_MIN, AMIGA_LIMIT_MAX));
			else
				SetPeriod(Period);

			ResumeNoteCut();
		}
		else
		{
			// With the Amiga limits the period stays at the lowest limit, so the next row plays the voice on there
			if (HasSongFlag(FLAG_AMIGA_LIMITS))
			{
				SetPeriod(AMIGA_LIMIT_MIN);
				SetPeriodAdd(-AMIGA_LIMIT_MIN);
			}
			else
			{
				SetPeriod(0);
			}

			PauseVoice();
		}
	}

	// ----------------------------------------------------------------
	// Function:	ResetPeriodAdd
	// Description:	N/A
	// ----------------------------------------------------------------
	void ResetPeriodAdd()
	{
		if (GetPeriodAdd() != 0)
		{
			SetPeriodAdd(0);

			if (GetPeriod() > 0)
				ResumeNoteCut();
			else
				PauseVoice();
		}
	}

	// ----------------------------------------------------------------
	// Function:	InitArpeggio
	// Description:	N/A
	// ----------------------------------------------------------------
	void InitArpeggio()
	{
		UpdateArpeggio(0);
	}

	// ----------------------------------------------------------------
	// Function:	UpdateArpeggio
	// Description:	N/A
	// ----------------------------------------------------------------
	void UpdateArpeggio(int Tick)
	{
		if (GetActiveSample() == nullptr && !IsAdlibChannel())
			return;

		// An arpeggio after a note cut stops the voice
		if (m_ArpeggioNote == F_MOD_NOTE_KEY_OFF)
		{
			StopVoice();
			return;
		}

		int Note = m_ArpeggioNote;

		switch (Tick % 3)
		{
			case 1:
				Note += m_LastParam >> 4;
				break;

			case 2:
				Note += m_LastParam & 0xF;
				break;
		}

		SetPeriodAdd(ComputeNotePeriod(Note, m_LastC4Frequency) - GetPeriod());
		ResumeNoteCut();
	}

	// ----------------------------------------------------------------
	// Function:	InitVolumeSlide
	// Description:	N/A
	// ----------------------------------------------------------------
	void InitVolumeSlide()
	{
		// K and L only slide after tick 0
		if (m_Note.m_Effect == EFFECT_D_VOLUME_SLIDE)
			UpdateVolumeSlide(0);
	}

	// ----------------------------------------------------------------
	// Function:	UpdateVolumeSlide
	// Description:	N/A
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
		const bool bST300VolumeSlides = HasSongFlag(FLAG_ST300_VOLUMESLIDES);

		if (bFineVolSlideUp || bFineVolSlideDown)
		{
			// Fine volume slides only on tick 0
			if (Tick > 0)
				return false;

			if (bFineVolSlideUp)
				UpdateVolume(GetVolume() + a);	// Fine Volume Slide Up
			else
				UpdateVolume(GetVolume() - b);	// Fine Volume Slide Down

			return true;
		}
		else if (Tick > 0 || bST300VolumeSlides || m_LastParam == 0x0F || m_LastParam == 0xF0)
		{
			if (b)
				UpdateVolume(GetVolume() - b);	// Volume Slide Down
			else
				UpdateVolume(GetVolume() + a);	// Volume Slide Up

			return true;
		}

		return false;
	}

	// ----------------------------------------------------------------
	// Function:	InitPortaUp
	// Description:	N/A
	// ----------------------------------------------------------------
	void InitPortaUp()
	{
		UpdatePortaUp(0);
	}

	// ----------------------------------------------------------------
	// Function:	UpdatePortaUp
	// Description:	N/A
	// ----------------------------------------------------------------
	void UpdatePortaUp(int Tick)
	{
		if (GetPeriod() > 0)
		{
			int Slide = 0;

			if (Tick == 0)
			{
				if (m_LastParam <= 0xE0)
					return;

				if (m_LastParam <= 0xF0)
					Slide = m_LastParam & 0xF; // Extra fine portamento
				else
					Slide = (m_LastParam & 0xF) << 2; // Fine portamento
			}
			else
			{
				if (m_LastParam >= 0xE0)
					return;

				Slide = m_LastParam << 2;
			}

			const int NewPeriod = GetCurrentPeriod() - Slide;

			SetPeriodAdd(0);
			SetPeriodWithLimit(NewPeriod);
		}
	}

	// ----------------------------------------------------------------
	// Function:	InitPortaDown
	// Description:	N/A
	// ----------------------------------------------------------------
	void InitPortaDown()
	{
		UpdatePortaDown(0);
	}

	// ----------------------------------------------------------------
	// Function:	UpdatePortaDown
	// Description:	N/A
	// ----------------------------------------------------------------
	void UpdatePortaDown(int Tick)
	{
		if (GetPeriod() > 0)
		{
			int Slide = 0;

			if (Tick == 0)
			{
				if (m_LastParam <= 0xE0)
					return;

				if (m_LastParam <= 0xF0)
					Slide = m_LastParam & 0xF; // Extra fine portamento
				else
					Slide = (m_LastParam & 0xF) << 2; // Fine portamento
			}
			else
			{
				if (m_LastParam >= 0xE0)
					return;

				Slide = m_LastParam << 2;
			}

			const int NewPeriod = FMin((GetCurrentPeriod() + Slide) & 0xFFFF, PERIOD_LIMIT_MAX);

			SetPeriodAdd(0);
			SetPeriodWithLimit(NewPeriod);
		}
	}

	// ----------------------------------------------------------------
	// Function:	UpdateTonePorta
	// Description:	N/A
	// ----------------------------------------------------------------
	void UpdateTonePorta()
	{
		if (m_TonePortaPeriod > 0)
		{
			const bool bTonePorta = m_Note.m_Effect == EFFECT_G_TONE_PORTA;

			// G sets a period 0 to the note without playing the voice on, while L slides up from 0
			if (GetPeriod() == 0 && bTonePorta)
			{
				SetPeriod(m_TonePortaPeriod);
				SetPeriodAdd(0);

				// The low byte of the note period becomes the speed unless it is 0. This could be a bug in ST3
				const int Speed = m_TonePortaPeriod & 0xFF;
				if (Speed != 0)
					m_TonePortaSpeed = int16(Speed) << 2;
			}
			else
			{
				// G stores its speed after tick 0 only, so a G row at speed 1 keeps the old speed
				if (bTonePorta && m_Note.m_EffectParam != 0)
					m_TonePortaSpeed = int16(m_Note.m_EffectParam) << 2;

				if (GetPeriod() != m_TonePortaPeriod)
				{
					if (GetPeriod() < m_TonePortaPeriod)
						SetPeriodWithLimit(FMin(int(m_TonePortaPeriod), (GetPeriod() + m_TonePortaSpeed) & 0xFFFF));
					else
						SetPeriodWithLimit(FMax(int(m_TonePortaPeriod), GetPeriod() - m_TonePortaSpeed));

					SetPeriodAdd(0);
					UpdateGlissando();
				}
			}

			// G writes its speed back to the parameter, so a pattern delay repeat stores it as the last parameter
			if (bTonePorta)
				m_Note.m_EffectParam = uint8(m_TonePortaSpeed >> 2);
		}
	}

	// ----------------------------------------------------------------
	// Function:	UpdateGlissando
	// Description:	N/A
	// ----------------------------------------------------------------
	void UpdateGlissando()
	{
		if (m_GlissandoControl)
		{
			// ST3 finds the note at C4 frequency 8363 and keeps the period when it doesn't fit in 16 bits
			const uint32 Period = uint32(GetPeriod()) * m_LastC4Frequency / C4_FREQUENCY;
			if (Period > 0xFFFF)
				return;

			// Each octave ends halfway between its B and the next C
			int Octave = 0;
			for (uint32 OctaveEnd = 8 * (FModuleUtil::ms_aS3MPeriodTable[11] + FModuleUtil::ms_aS3MPeriodTable[0] / 2); Period < OctaveEnd; OctaveEnd >>= 1)
				Octave++;

			// B is never picked and the distance wraps in 16 bits
			int Note = 0;
			int MinDistance = 0x7FFF;
			for (int i = 0; i < 11; i++)
			{
				const int Distance = FMath::Abs(int(int16((16 * FModuleUtil::ms_aS3MPeriodTable[i] >> Octave) - int(Period))));
				if (Distance < MinDistance)
				{
					Note = i;
					MinDistance = Distance;
				}
			}

			const uint32 NotePeriod = uint32(ComputeNotePeriod(Octave * 12 + Note, C4_FREQUENCY));
			if (NotePeriod * C4_FREQUENCY < uint32(m_LastC4Frequency) << 16)
			{
				const int GlissandoPeriod = int(NotePeriod * C4_FREQUENCY / m_LastC4Frequency);
				SetPeriodAdd(GlissandoPeriod - GetPeriod());

				// Octaves 11 and 12 round to 0, which holds the voice until the period is set again
				if (GlissandoPeriod == 0)
					PauseVoice();
			}
		}
	}

	// ----------------------------------------------------------------
	// Function:	UpdateVibratoParam
	// Description:	H and U store their parameter after tick 0 only and write it back like G
	// ----------------------------------------------------------------
	void UpdateVibratoParam()
	{
		const uint8 Param = m_Note.m_EffectParam != 0 ? m_Note.m_EffectParam : m_VibratoParam;

		if ((Param & 0xF0) == 0)
			m_VibratoParam = (m_VibratoParam & 0xF0) | Param;
		else
			m_VibratoParam = Param;

		m_Note.m_EffectParam = m_VibratoParam;
	}

	// ----------------------------------------------------------------
	// Function:	UpdateVibrato
	// Description:	Fine vibrato has a quarter of the depth
	// ----------------------------------------------------------------
	void UpdateVibrato(const bool bFine)
	{
		if (GetPeriod() > 0)
		{
			const uint8 Speed = m_VibratoParam >> 4;
			const uint8 Depth = m_VibratoParam & 0xF;

			// The ST2 vibrato flag doubles the depth
			const int Shift = (bFine ? 7 : 5) - (HasSongFlag(FLAG_ST2_VIBRATO) ? 1 : 0);

			if (m_VibratoControl & 4)
				m_VibratoPosition &= 0x3F;
			else if (m_VibratoPosition & 0x40)
				m_VibratoPosition = 0;

			switch (m_VibratoControl & 3)
			{
				case 0: // Sine
					SetPeriodAdd(Depth * FModuleUtil::ms_aVibratoSineTable[m_VibratoPosition] >> Shift);
					break;

				case 1: // Ramp down, which starts at 0
					SetPeriodAdd(m_VibratoPosition > 0 ? Depth * (m_VibratoPosition - 32) * 8 >> Shift : 0);
					break;

				case 2: // Square with a high of 255
					SetPeriodAdd(m_VibratoPosition < 32 ? Depth * 255 >> Shift : 0);
					break;

				case 3: // Random
					SetPeriodAdd(Depth * FModuleUtil::ms_aVibratoSineTable[m_VibratoPosition] >> Shift);
					m_VibratoPosition += (m_WaveformRandom >> 1) & 0xF;
					break;
			}

			m_VibratoPosition = (m_VibratoPosition + Speed) & 0x3F;
			ResumeNoteCut();
		}
	}

	// ----------------------------------------------------------------
	// Function:	UpdateTremolo
	// Description:	N/A
	// ----------------------------------------------------------------
	void UpdateTremolo()
	{
		if (m_NoteVolume > 0)
		{
			const uint8 TremoloSpeed = m_LastParam >> 4;
			const uint8 TremoloDepth = m_LastParam & 0xF;

			if (m_TremoloControl & 4)
				m_VibratoPosition &= 0x3F;
			else if (m_VibratoPosition & 0x40)
				m_VibratoPosition = 0;

			int Tremolo = 0;

			switch (m_TremoloControl & 3)
			{
				case 0: // Sine
					Tremolo = TremoloDepth * FModuleUtil::ms_aVibratoSineTable[m_VibratoPosition] >> 7;
					break;

				case 1: // Ramp down
					Tremolo = m_VibratoPosition > 0 ? TremoloDepth * (m_VibratoPosition - 32) >> 4 : 0;
					break;

				case 2: // Square
					Tremolo = m_VibratoPosition < 32 ? TremoloDepth * 255 >> 7 : 0;
					break;

				case 3: // Random
					Tremolo = TremoloDepth * FModuleUtil::ms_aVibratoSineTable[m_VibratoPosition] >> 7;
					m_VibratoPosition += (m_WaveformRandom >> 1) & 0xF;
					break;
			}

			UpdateVolume(m_NoteVolume + Tremolo);
			m_VibratoPosition = (m_VibratoPosition + TremoloSpeed) & 0x3F;
		}
	}

	// ----------------------------------------------------------------
	// Function:	UpdateTremor
	// Description:	Turns the volume off and back on to the note volume, which drops volume slides, retrigger changes and the tremolo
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
			UpdateVolume(0);
		}
		else
		{
			m_TremorOn = 1;
			m_TremorTick = m_LastParam >> 4;
			UpdateVolume(m_NoteVolume);
		}
	}

	// ----------------------------------------------------------------
	// Function:	UpdateRetrig
	// Description:	N/A
	// ----------------------------------------------------------------
	void UpdateRetrig()
	{
		const int RetrigVol = m_LastParam >> 4;
		const int RetrigRate = m_LastParam & 0xF;

		if (!RetrigRate || m_TickCounter < RetrigRate)
		{
			++m_TickCounter;
			return;
		}

		m_TickCounter = 1;

		// An AdLib voice is not played again and only its volume changes
		if (!IsAdlibChannel() && !m_bKeyOff && !m_bZeroVolumeCut)
		{
			// A stopped voice stays stopped but plays on from the start when it resumes
			if (m_bNoteCut)
			{
				m_bResumeFromStart = true;
			}
			else
			{
				SetTrigPosition(0);
				RetrigVoice();
			}
		}

		// The volume is set on every retrigger, even when it doesn't change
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
				NewVolume = NewVolume * 10 >> 4;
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
				NewVolume = NewVolume * 3 >> 1;
				break;
			case 0xF:
				NewVolume <<= 1;
				break;
		};

		UpdateVolume(NewVolume);
	}

	// ----------------------------------------------------------------
	// Function:	DoNoteCut
	// Description:	N/A
	// ----------------------------------------------------------------
	void DoNoteCut()
	{
		// ST3 doesn't cut an AdLib note
		if (IsAdlibChannel())
			return;

		if (m_TickCounter > 0 && --m_TickCounter == 0)
		{
			StopVoice();
			m_bNoteCut = true;
		}
	}

	// ----------------------------------------------------------------
	// Function:	PauseVoice
	// Description:	N/A
	// ----------------------------------------------------------------
	void PauseVoice()
	{
		if (IsPlaying())
			m_bNoteCut = true;

		StopVoice();
	}

	// ----------------------------------------------------------------
	// Function:	ResumeNoteCut
	// Description:	N/A
	// ----------------------------------------------------------------
	void ResumeNoteCut()
	{
		if (m_bNoteCut)
		{
			if (m_bResumeFromStart)
			{
				SetTrigPosition(0);
				RetrigVoice();
			}
			else
			{
				ResumeVoice();
			}

			m_bNoteCut = false;
			m_bResumeFromStart = false;
		}
	}

	// ----------------------------------------------------------------
	// Function:	DoNoteDelay
	// Description:	N/A
	// ----------------------------------------------------------------
	void DoNoteDelay()
	{
		if (m_TickCounter > 0 && --m_TickCounter == 0)
			ProcessNote();
	}

	// ----------------------------------------------------------------
	// Function:	IsTonePortamento
	// Description:	N/A
	// ----------------------------------------------------------------
	bool IsTonePortamento() const
	{
		const int c = m_Note.m_Effect;
		return c == EFFECT_G_TONE_PORTA || c == EFFECT_L_VOLSLIDE_TONE_PORTA;
	}

	// ----------------------------------------------------------------
	// Function:	IsKeyOff
	// Description:	N/A
	// ----------------------------------------------------------------
	bool IsKeyOff() const
	{
		return m_Note.m_NoteNumber == F_MOD_NOTE_KEY_OFF;
	}

	// ----------------------------------------------------------------
	// Function:	IsAdlibChannel
	// Description:	N/A
	// ----------------------------------------------------------------
	bool IsAdlibChannel() const
	{
		return GetSong()->GetAdlibChannel(GetChannel()) != -1;
	}

private:
	// ----------------------------------------------------------------
	// Function:	GetSong
	// Description:	Returns the song, which is an ST3 song in the ST3 replayer
	// ----------------------------------------------------------------
	const FModuleSong_ST3* GetSong() const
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
	FModuleSequencer_ST3* m_pSequencer;		// Song flow shared by all channels
	int32 m_SampleOffset = 0;
	int32 m_SampleOffset00 = 0;
	uint16 m_WaveformRandom = 0;
	uint16 m_LastC4Frequency = C4_FREQUENCY;
	uint16 m_TonePortaPeriod = 0;
	int16 m_TonePortaSpeed = 0;
	uint8 m_LastParam = 0;
	uint8 m_GlissandoControl = 0;
	uint8 m_ArpeggioNote = 0;				// Last note read from the pattern
	uint8 m_VibratoPosition = 0;
	uint8 m_VibratoControl = 0;
	uint8 m_VibratoParam = 0;
	uint8 m_TremoloControl = 0;
	uint8 m_StereoControl = 0;
	uint8 m_TickCounter = 0;				// Shared by Q, SC and SD
	uint8 m_TremorTick = 0;
	uint8 m_TremorOn = 0;
	uint8 m_NoteVolume = 0;					// Volume from the instrument or volume column
	uint8 m_GlobalVolume = 64;				// Global volume read when the volume was last set
	uint8 m_ZeroVolumeRows = 0;				// Rows without data at volume 0 left until the voice stops
	bool m_bKeyOff = false;
	bool m_bNoteCut = false;
	bool m_bResumeFromStart = false;		// A Q on a stopped voice restarts it when it resumes
	bool m_bZeroVolumeCut = false;			// Zero volume optimization stopped the voice and only an instrument plays it again
};
