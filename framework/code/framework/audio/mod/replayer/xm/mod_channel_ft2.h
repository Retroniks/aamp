// ----------------------------------------------------------------
// File: mod_channel_ft2.h
//
// Todo: Emulate FT2 E60 bug
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/math/math.h>
#include <framework/audio/mod/replayer/mod_channel.h>
#include <framework/audio/mod/replayer/mod_util.h>
#include "mod_sequencer_ft2.h"

// ----------------------------------------------------------------
// Class:		FModuleChannel_FT2
// Description:	Fast Tracker II emulation
// ----------------------------------------------------------------
class FModuleChannel_FT2 : public FModuleChannel
{
	struct LEnvelopeState
	{
		// Restart from the first point
		void Retrig();
		// Stop the counter before the point it runs toward
		void KeyOff(const FModuleInstrument::LEnvelope& Envelope);
		// Jump to a tick
		void SetPosition(const FModuleInstrument::LEnvelope& Envelope, int Tick);
		// Advance one tick and return the value in 8.8 fixed point
		int16 Tick(const FModuleInstrument::LEnvelope& Envelope, bool bSustainActive);

		uint16 m_Counter = 0;							// Ticks, compared with the x of the point it runs toward
		uint8 m_iPoint = 0;								// Point the counter runs toward
		int16 m_Amplitude = 0;							// Value in 8.8 fixed point
		int16 m_Slope = 0;								// Amplitude step per tick
	};

public:
	static constexpr int MAX_PERIOD			= 32000;	// MAX_FRQ in FT2

	// Song format flags
	enum
	{
		FLAG_LINEAR_FREQUENCY_TABLE			= F_BIT(0),	// Linear period scale, if not set Amiga scale is assumed
		FLAG_NO_PANNING_RESET				= F_BIT(1)	// Used when playing .MOD with Fast Tracker II emulation
	};

	// Volume column effects
	enum
	{
		VOLCOL_VOLUME_SLIDE_DOWN			= 0x6,
		VOLCOL_VOLUME_SLIDE_UP				= 0x7,
		VOLCOL_FINE_VOLUME_SLIDE_DOWN		= 0x8,
		VOLCOL_FINE_VOLUME_SLIDE_UP			= 0x9,
		VOLCOL_SET_VIBRATO_SPEED			= 0xA,
		VOLCOL_VIBRATO						= 0xB,
		VOLCOL_SET_PANNING_POSITION			= 0xC,
		VOLCOL_PANNING_SLIDE_LEFT			= 0xD,
		VOLCOL_PANNING_SLIDE_RIGHT			= 0xE,
		VOLCOL_TONE_PORTA					= 0xF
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
		EFFECT_SET_SPEED					= 0xF,
		EFFECT_SET_GLOBAL_VOLUME			= 0x10,
		EFFECT_GLOBAL_VOLUME_SLIDE			= 0x11,
		EFFECT_KEY_OFF						= 0x14,
		EFFECT_SET_ENVELOPE_POSITION		= 0x15,
		EFFECT_PANNING_SLIDE				= 0x19,
		EFFECT_MULTI_RETRIG					= 0x1B,
		EFFECT_TREMOR						= 0x1D,
		EFFECT_EXTRA_FINE_PORTA				= 0x21
	};

	// Extra fine portamento effects (X1y and X2y)
	enum
	{
		EFFECT_EXTRA_FINE_PORTA_UP			= 0x1,
		EFFECT_EXTRA_FINE_PORTA_DOWN		= 0x2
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
	// Function:	FModuleChannel_FT2
	// Description:	N/A
	// ----------------------------------------------------------------
	explicit FModuleChannel_FT2(FModuleSequencer_FT2* pSequencer)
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
	// Function:	ProcessRow
	// Description:	N/A
	// ----------------------------------------------------------------
	virtual void ProcessRow(FModuleState* pState, const FModuleNote& Note) override
	{
		m_PrevEffect = m_Note.m_Effect;
		m_PrevEffectParam = m_Note.m_EffectParam;
		m_Note = Note;

		// Instrument number
		if (m_Note.m_iInstrument != -1)
			m_iLastInstrument = m_Note.m_iInstrument;

		// FT2 updates the instrument number but leaves the note to the delay tick
		if (IsNoteDelay())
		{
			InitNoteDelay(pState);
			return;
		}

		int NotePeriod = 0;

		// Note number, FT2 ignores it on a K00 row
		const bool bKeyOffEffect = IsKeyOffEffect();
		if (m_Note.m_NoteNumber != -1 && m_Note.m_NoteNumber != F_MOD_NOTE_KEY_OFF && !bKeyOffEffect)
			NotePeriod = HandleNewNote(m_Note.m_NoteNumber, IsTonePortamento());

		// FT2 starts the last note on an E90 row without a note before an instrument number resets the volume
		if (m_Note.m_NoteNumber == -1 && m_Note.m_Effect == EFFECT_E_COMMANDS && m_Note.m_EffectParam == 0x90)
			RetrigNote();

		// Handle Key Off
		if (IsKeyOffNote() || bKeyOffEffect)
		{
			KeyOff();

			if (m_Note.m_iInstrument != -1)
				RetrigVolume();
		}
		else if (m_Note.m_iInstrument != -1)
		{
			ResetInstrument();
		}

		// Effects
		InitEffects(pState, NotePeriod);
	}

	// ----------------------------------------------------------------
	// Function:	HandleNewNote
	// Description:	N/A
	// ----------------------------------------------------------------
	int HandleNewNote(int NoteNumber, bool bTonePorta)
	{
		if (!bTonePorta)
		{
			// FT2 remembers the note for retriggers and note delays without a note
			m_LastNoteNumber = int8(NoteNumber);

			if (!IsValidNote(m_iLastInstrument, NoteNumber))
			{
				ClearActiveInstrumentSample();
				StopVoice();
				return 0;
			}

			// Update instrument and sample
			SetActiveInstrumentSampleFromNote(m_iLastInstrument, NoteNumber);

			// Update fine-tune
			if (m_Note.m_Effect == EFFECT_E_COMMANDS && m_Note.GetEffectParamX() == EFFECT_E_SET_FINETUNE)
				m_LastFineTune = int8((m_Note.GetEffectParamY() << 4) - 128);
			else
				m_LastFineTune = int8(GetActiveSample()->m_FineTune);
		}

		if (GetActiveSample())
		{
			const int AbsoluteNoteNumber = NoteNumber + int(GetActiveSample()->m_RelativeNote);
			if (AbsoluteNoteNumber < -1 || AbsoluteNoteNumber > 118)
				return 0; // Note out of range

			// FT2 starts the sample on its note 0 but keeps the period and has no tone portamento target for it
			if (AbsoluteNoteNumber == -1)
			{
				if (!bTonePorta)
					RetrigVoice();

				return 0;
			}

			const int NotePeriod = ComputeNotePeriod(AbsoluteNoteNumber, m_LastFineTune);

			if (!IsValidNote(m_iLastInstrument, NoteNumber))
				return NotePeriod;

			if (!bTonePorta)
			{
				// Trig note
				SetPeriod(NotePeriod);
				SetPeriodAdd(0);
				RetrigVoice();
			}

			return NotePeriod;
		}

		return ComputeNotePeriod(NoteNumber, m_LastFineTune);
	}

	// ----------------------------------------------------------------
	// Function:	RetrigNote
	// Description:	Start the last note again for E90, E9x and Rxy
	// ----------------------------------------------------------------
	void RetrigNote()
	{
		// FT2 uses the current instrument and the sample finetune, which drops any portamento, vibrato and E5x
		if (m_LastNoteNumber != -1)
			HandleNewNote(m_LastNoteNumber, false);
	}

	// ----------------------------------------------------------------
	// Function:	InitEffects
	// Description:	Only on tick 0
	// ----------------------------------------------------------------
	void InitEffects(FModuleState* pState, int NotePeriod)
	{
		ResetPeriodAdd();

		const uint8 Effect = m_Note.m_Effect;
		const uint8 EffectParam = m_Note.m_EffectParam;
		const uint8 EffectParamX = EffectParam >> 4;
		const uint8 EffectParamY = EffectParam & 0xF;
		const uint8 VolumeColumn = m_Note.m_VolumeColumn;

		// FT2 also sets the volume for 0x51-0x5F, which SetVolume clamps to 64
		if (VolumeColumn >= 0x10 && VolumeColumn <= 0x5F)
			SetVolume(VolumeColumn - 0x10);
		else if (VolumeColumn)
		{
			const int8 VolumeColumnParam = VolumeColumn & 0xF;

			switch (VolumeColumn >> 4)
			{
				case VOLCOL_FINE_VOLUME_SLIDE_DOWN:
					DoFineVolumeSlide(-VolumeColumnParam);
					break;

				case VOLCOL_FINE_VOLUME_SLIDE_UP:
					DoFineVolumeSlide(VolumeColumnParam);
					break;

				case VOLCOL_SET_VIBRATO_SPEED:
					InitVibrato(VolumeColumnParam, 0);
					break;

				case VOLCOL_SET_PANNING_POSITION:
					SetPanning(VolumeColumnParam << 4);
					break;

				case VOLCOL_TONE_PORTA:
					// FT2 keeps the target and speed on an E90 row
					if (IsTonePortamento())
						InitTonePorta(NotePeriod, VolumeColumnParam << 4);
					break;
			}
		}

		if (Effect != 0 || EffectParam != 0)
		{
			switch (m_Note.m_Effect)
			{
				case EFFECT_TONE_PORTA:
					// FT2 only takes the speed from the volume column when it has a tone portamento too
					InitTonePorta(NotePeriod, VolumeColumn >> 4 == VOLCOL_TONE_PORTA ? 0 : EffectParam);
					break;

				case EFFECT_VOLSLIDE_TONE_PORTA:
					InitTonePorta(NotePeriod, 0);
					// fall through
				case EFFECT_VOLSLIDE_VIBRATO:
				case EFFECT_VOLUME_SLIDE:
					SetVolumeAdd(0);
					break;

				case EFFECT_SET_PANNING:
					SetPanning(EffectParam);
					break;

				case EFFECT_SAMPLE_OFFSET:
					DoSampleOffset(int32(EffectParam) << 8);
					break;

				case EFFECT_PATTERN_JUMP:
					m_pSequencer->SetPatternJump(EffectParam);
					break;

				case EFFECT_SET_VOLUME:
					SetVolume(EffectParam);
					SetVolumeAdd(0);
					break;

				case EFFECT_PATTERN_BREAK:
				{
					// FT2 goes to row 0 when the break row is above 63
					const int Row = EffectParamX * 10 + EffectParamY;
					m_pSequencer->SetPatternBreak(Row <= 63 ? Row : 0);
					break;
				}

				case EFFECT_E_COMMANDS:
					switch (EffectParamX)
					{
						case EFFECT_E_FINE_PORTA_UP:
							DoFinePortaUp(EffectParamY);
							break;

						case EFFECT_E_FINE_PORTA_DOWN:
							DoFinePortaDown(EffectParamY);
							break;

						case EFFECT_E_SET_GLISSANDO_CTRL:
							m_GlissandoControl = EffectParamY;
							FlagMixerChange(F_MOD_MIXERCHANGE_PERIOD);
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

						case EFFECT_E_FINE_VOLSLIDE_UP:
							SetVolumeAdd(0);
							if (EffectParamY)
								m_FineVolumeSlideUpSpeed = EffectParamY;

							DoFineVolumeSlide(m_FineVolumeSlideUpSpeed);
							break;

						case EFFECT_E_FINE_VOLSLIDE_DOWN:
							SetVolumeAdd(0);
							if (EffectParamY)
								m_FineVolumeSlideDownSpeed = EffectParamY;

							DoFineVolumeSlide(-m_FineVolumeSlideDownSpeed);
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
					// F00 sets speed 0, which ends the song
					if (EffectParam <= 0x1F)
						pState->SetSpeed(EffectParam);
					else
						pState->SetTempo(EffectParam);
					break;

				case EFFECT_SET_GLOBAL_VOLUME:
					m_pSequencer->SetGlobalVolume(EffectParam);
					break;

				case EFFECT_SET_ENVELOPE_POSITION:
				{
					const FModuleInstrument_FT2* pInstrument = GetActiveInstrument();
					if (pInstrument != nullptr)
					{
						if (pInstrument->HasVolumeEnvelope())
							m_VolumeEnvelope.SetPosition(pInstrument->m_VolumeEnvelope, EffectParam);

						// FT2 bug: the panning envelope position is set when the volume envelope has a sustain point
						if (pInstrument->m_VolumeEnvelope.m_Flags & FModuleInstrument::ENVELOPE_FLAG_SUSTAIN)
							m_PanningEnvelope.SetPosition(pInstrument->m_PanningEnvelope, EffectParam);
					}
					break;
				}

				case EFFECT_MULTI_RETRIG:
					InitMultiRetrig(EffectParamX, EffectParamY);
					break;

				case EFFECT_TREMOR:
					SetVolumeAdd(0);
					break;

				case EFFECT_EXTRA_FINE_PORTA:
					switch (EffectParamX)
					{
						case EFFECT_EXTRA_FINE_PORTA_UP:
							DoExtraFinePortaUp(EffectParamY);
							break;

						case EFFECT_EXTRA_FINE_PORTA_DOWN:
							DoExtraFinePortaDown(EffectParamY);
							break;
					}
					break;
			}
		}

		// Instrument
		ProcessInstrument(pState);
	}

	// ----------------------------------------------------------------
	// Function:	InitNoteDelay
	// Description:	Tick 0 of a delayed note
	// ----------------------------------------------------------------
	void InitNoteDelay(const FModuleState* pState)
	{
		ResetPeriodAdd();

		// FT2 skips all tick 0 effects
		ProcessInstrument(pState);
	}

	// ----------------------------------------------------------------
	// Function:	ProcessEffects
	// Description:	Only on tick > 0
	// ----------------------------------------------------------------
	virtual void ProcessEffects(FModuleState* pState) override
	{
		const uint8 Effect = m_Note.m_Effect;
		const uint8 EffectParam = m_Note.m_EffectParam;
		const uint8 EffectParamX = EffectParam >> 4;
		const uint8 EffectParamY = EffectParam & 0xF;
		const uint8 VolumeColumn = m_Note.m_VolumeColumn;

		const int Tick = pState->GetTick();

		// FT2 stores the effect memory here and not on tick 0 so a row at speed 1 leaves it alone
		if (VolumeColumn)
		{
			switch (VolumeColumn >> 4)
			{
				// FT2 has no memory for the volume column volume slides
				case VOLCOL_VOLUME_SLIDE_DOWN:
					SetVolume(GetVolume() - (VolumeColumn & 0xF));
					break;

				case VOLCOL_VOLUME_SLIDE_UP:
					SetVolume(GetVolume() + (VolumeColumn & 0xF));
					break;

				case VOLCOL_VIBRATO:
					InitVibrato(0, VolumeColumn & 0xF);
					UpdateVibrato();
					break;

				// FT2 has no memory for the volume column panning slides
				case VOLCOL_PANNING_SLIDE_LEFT:
				{
					// FT2 bug: a parameter of 0 sets the panning to 0
					const int Speed = VolumeColumn & 0xF;
					SetPanning(Speed != 0 ? GetPanning() - Speed : 0);
					break;
				}

				case VOLCOL_PANNING_SLIDE_RIGHT:
					SetPanning(GetPanning() + (VolumeColumn & 0xF));
					break;

				case VOLCOL_TONE_PORTA:
					UpdateTonePorta();
					break;
			}
		}

		if (Effect != 0 || EffectParam != 0)
		{
			switch (m_Note.m_Effect)
			{
				case EFFECT_ARPEGGIO:
					DoArpeggio(pState);
					break;

				case EFFECT_PORTA_UP:
					InitPortaUp(EffectParam);
					UpdatePortaUp();
					break;

				case EFFECT_PORTA_DOWN:
					InitPortaDown(EffectParam);
					UpdatePortaDown();
					break;

				case EFFECT_TONE_PORTA:
					UpdateTonePorta();
					break;

				case EFFECT_VIBRATO:
					// FT2 sets vibrato parameters on every tick after the volume column vibrato
					InitVibrato(EffectParamX, EffectParamY);
					UpdateVibrato();
					break;

				case EFFECT_VOLSLIDE_TONE_PORTA:
					InitVolumeSlide(EffectParamX, EffectParamY);
					UpdateVolumeSlide();
					UpdateTonePorta();
					break;

				case EFFECT_VOLSLIDE_VIBRATO:
					InitVolumeSlide(EffectParamX, EffectParamY);
					UpdateVolumeSlide();
					UpdateVibrato();
					break;

				case EFFECT_TREMOLO:
					InitTremolo(EffectParamX, EffectParamY);
					UpdateTremolo();
					break;

				case EFFECT_VOLUME_SLIDE:
					InitVolumeSlide(EffectParamX, EffectParamY);
					UpdateVolumeSlide();
					break;

				case EFFECT_E_COMMANDS:
					switch (EffectParamX)
					{
						case EFFECT_E_RETRIG:
							if (EffectParamY && Tick % EffectParamY == 0)
							{
								RetrigNote();

								// FT2 also retriggers envelopes, auto vibrato and effect waveforms
								RetrigEnvelopeVibrato();
							}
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

				case EFFECT_GLOBAL_VOLUME_SLIDE:
					InitGlobalVolumeSlide(EffectParamX, EffectParamY);
					UpdateGlobalVolumeSlide(pState);
					break;

				case EFFECT_KEY_OFF:
					// FT2 only compares the lower 5 bits and also runs this on tick 0 of rows repeated by pattern delay
					if (Tick == (EffectParam & 31))
						KeyOff();
					break;

				case EFFECT_PANNING_SLIDE:
					InitPanSlide(EffectParamX, EffectParamY);
					UpdatePanSlide();
					break;

				case EFFECT_MULTI_RETRIG:
					UpdateMultiRetrig();
					break;

				case EFFECT_TREMOR:
					InitTremor(EffectParamX, EffectParamY);
					UpdateTremor();
					break;
			}
		}

		// Instrument
		ProcessInstrument(pState);
	}

	// ----------------------------------------------------------------
	// Function:	ProcessInstrument
	// Description:	Envelopes, Fade Out, Vibrato
	// ----------------------------------------------------------------
	void ProcessInstrument(const FModuleState* pState)
	{
		// FT2 reads the global volume here for each channel in turn, so a change reaches earlier channels on their next volume update
		const uint8 GlobalVolume = uint8(pState->GetGlobalVolume());
		const bool bGlobalVolumeChanged = m_GlobalVolume != GlobalVolume;
		m_GlobalVolume = GlobalVolume;

		const FModuleInstrument_FT2* pInstrument = GetActiveInstrument();
		if (!pInstrument)
			return;

		// FT2 updates the volume on every tick while the volume envelope is on or the key is off
		if (bGlobalVolumeChanged && (pInstrument->HasVolumeEnvelope() || m_bKeyOff))
			FlagMixerChange(F_MOD_MIXERCHANGE_VOLUME);

		// Vibrato
		if (pInstrument->m_Vibrato.m_Depth > 0)
			ProcessInstrumentVibrato();
		else
			SetPeriodAdd2(0);

		// Volume Fade Out
		if (m_bKeyOff && m_FadeOutVolume && m_FadeOutSpeed)
		{
			if (m_FadeOutVolume > m_FadeOutSpeed)
				m_FadeOutVolume -= m_FadeOutSpeed;
			else
				m_FadeOutVolume = 0;

			FlagMixerChange(F_MOD_MIXERCHANGE_VOLUME);
		}

		// Envelopes. FT2 steps through the points of the active instrument, which a note switching instrument without retriggering can change
		// FT2 uses a full volume and centered panning for an instrument without the envelope
		const uint8 EnvelopeVolume = pInstrument->HasVolumeEnvelope() ? uint8(m_VolumeEnvelope.Tick(pInstrument->m_VolumeEnvelope, !m_bKeyOff) >> 8) : 64;
		if (m_EnvelopeVolume != EnvelopeVolume)
		{
			m_EnvelopeVolume = EnvelopeVolume;
			FlagMixerChange(F_MOD_MIXERCHANGE_VOLUME);
		}

		const int16 EnvelopePanning = pInstrument->HasPanningEnvelope() ? m_PanningEnvelope.Tick(pInstrument->m_PanningEnvelope, !m_bKeyOff) : int16(32 << 8);
		if (m_EnvelopePanning != EnvelopePanning)
		{
			m_EnvelopePanning = EnvelopePanning;
			FlagMixerChange(F_MOD_MIXERCHANGE_VOLUME);
		}
	}

	// ----------------------------------------------------------------
	// Function:	ProcessInstrumentVibrato
	// Description:	N/A
	// ----------------------------------------------------------------
	void ProcessInstrumentVibrato()
	{
		const FModuleInstrument_FT2* pInstrument = GetActiveInstrument();
		const int VibDepth = pInstrument->m_Vibrato.m_Depth;

		// Sweep the amplitude up to the depth while the key is held
		// FT2 uses the sweep step alone as amplitude after key off
		uint16 Amplitude = m_InstVibAmp;
		if (m_InstVibSweep > 0)
		{
			Amplitude = m_InstVibSweep;
			if (!m_bKeyOff)
			{
				Amplitude = uint16(Amplitude + m_InstVibAmp);
				if ((Amplitude >> 8) > VibDepth)
				{
					Amplitude = uint16(VibDepth << 8);
					m_InstVibSweep = 0;
				}

				m_InstVibAmp = Amplitude;
			}
		}

		// FT2 advances the position before reading the wave
		m_InstVibPosition = uint8(m_InstVibPosition + pInstrument->m_Vibrato.m_Rate);

		int Vibrato;
		switch (pInstrument->m_Vibrato.m_Type)
		{
			case 1: // Square
				Vibrato = m_InstVibPosition > 127 ? 64 : -64;
				break;
			case 2: // Ramp up
				Vibrato = (((m_InstVibPosition >> 1) + 64) & 127) - 64;
				break;
			case 3: // Ramp down
				Vibrato = ((-(m_InstVibPosition >> 1) + 64) & 127) - 64;
				break;
			default: // Sine
				Vibrato = -FModuleUtil::ms_aXMAutoVibratoSineTable[m_InstVibPosition];
				break;
		}

		SetPeriodAdd2(int16(Vibrato << 2) * int16(Amplitude) >> 16);
	}

	// ----------------------------------------------------------------
	// Function:	ComputeFinalVolume
	// Description:	N/A
	// ----------------------------------------------------------------
	virtual void ComputeFinalVolume(int& rVolumeL, int& rVolumeR) const override
	{
		const uint64 FinalVolume = m_FadeOutVolume * m_EnvelopeVolume * FClamp(GetVolume() + GetVolumeAdd(), 0, 64) >> 15;
		const uint8 FinalPanning = uint8(GetPanning() + (int16(m_EnvelopePanning - (32 << 8)) * (128 - FMath::Abs(GetPanning() - 128)) >> 13));
		const int VolumeL = int(FinalVolume * uint64(FModuleUtil::ms_aXMPanningTable[256 - FinalPanning]) >> 16);
		const int VolumeR = int(FinalVolume * uint64(FModuleUtil::ms_aXMPanningTable[FinalPanning]) >> 16);

		rVolumeL = VolumeL * m_GlobalVolume >> 6;
		rVolumeR = VolumeR * m_GlobalVolume >> 6;
	}

	// ----------------------------------------------------------------
	// Function:	ComputeFinalFrequency
	// Description:	N/A
	// ----------------------------------------------------------------
	virtual int ComputeFinalFrequency() const override
	{
		const int Period = ComputeFinalPeriod();

		if (Period == 0)
			return 0;

		if (HasSongFlag(FLAG_LINEAR_FREQUENCY_TABLE))
		{
			// FT2 computes the frequency from 9216 - Period in 16 bits, so periods above 9216 wrap around
			const uint16 InvPeriod = uint16(12*192*4 - Period);
			const int Octave = (14 - InvPeriod / 768) & 31;
			const int Fraction = InvPeriod % 768;
			const int Frequency = Fraction ? FModuleUtil::ms_aXMLinearFreqTable[768 - Fraction] << 3 : FModuleUtil::ms_aXMLinearFreqTable[0] << 2;

			return Frequency >> Octave;
		}
		else
		{
			return 8363*1712 / Period;
		}
	}

	// ----------------------------------------------------------------
	// Function:	ComputeFinalPeriod
	// Description:	N/A
	// ----------------------------------------------------------------
	int ComputeFinalPeriod() const
	{
		const uint16 FinalPeriod = uint16(GetPeriod() + GetPeriodAdd() + GetPeriodAdd2());

		// FT2 zeroes out-of-range period when auto vibrato is active
		const FModuleInstrument_FT2* pInstrument = GetActiveInstrument();
		if (pInstrument != nullptr && pInstrument->m_Vibrato.m_Depth > 0 && FinalPeriod >= MAX_PERIOD)
			return 0;

		return FinalPeriod;
	}

	// ----------------------------------------------------------------
	// Function:	ComputeNotePeriod
	// Description:	N/A
	// ----------------------------------------------------------------
	int ComputeNotePeriod(int Note, int FineTune) const
	{
		// Emulate same precision as FT2
		const uint FT2FineTune = uint8(FineTune >> 3);
		const uint FT2Tone = (Note << 4) + ((FT2FineTune + 16) & 0xFF);
		F_ASSERT(FT2Tone < 12*10*16 + 16);

		return ComputeTonePeriod(FT2Tone);
	}

	// ----------------------------------------------------------------
	// Function:	ComputeTonePeriod
	// Description:	Period of an FT2 note table index
	// ----------------------------------------------------------------
	int ComputeTonePeriod(int Tone) const
	{
		if (HasSongFlag(FLAG_LINEAR_FREQUENCY_TABLE))
			return ((12*10*16 + 16) * 4) - (Tone << 2); // Linear periods
		else
			return FModuleUtil::ms_aXMAmigaPeriodTable[Tone]; // Amiga periods
	}

	// ----------------------------------------------------------------
	// Function:	ComputeArpeggioPeriod
	// Description:	Snap period to the note table and raise it by the arpeggio note
	// ----------------------------------------------------------------
	int ComputeArpeggioPeriod(int Period, int Note) const
	{
		const int FineTune = (m_LastFineTune >> 3) + 16;

		// FT2 only searches the first 8 octaves
		int LowTone = 0;
		int HighTone = 8*12*16;
		for (int i = 0; i < 8; ++i)
		{
			const int MidTone = ((LowTone + HighTone) >> 1) & ~15;
			if (Period >= ComputeTonePeriod(FMax(MidTone + FineTune - 8, 0)))
				HighTone = MidTone;
			else
				LowTone = MidTone;
		}

		// FT2 clamps to the end of the 8th octave
		int Tone = LowTone + FineTune + (Note << 4);
		if (Tone >= 8*12*16 + 15 - 1)
			Tone = 8*12*16 + 16 - 1;

		return ComputeTonePeriod(Tone);
	}

	// ----------------------------------------------------------------
	// Function:	ResetPeriodAdd
	// Description:	N/A
	// ----------------------------------------------------------------
	void ResetPeriodAdd()
	{
		// Reset if previous effect was vibrato or arpeggio. FT2 keeps the period of the previous row on tick 0 of an arpeggio that starts on this row
		if ((m_PrevEffect == EFFECT_VIBRATO || m_PrevEffect == EFFECT_VOLSLIDE_VIBRATO) && m_Note.m_Effect != EFFECT_VIBRATO && m_Note.m_Effect != EFFECT_VOLSLIDE_VIBRATO)
			SetPeriodAdd(0);
		else if (m_PrevEffect == EFFECT_ARPEGGIO && m_PrevEffectParam != 0x0)
			SetPeriodAdd(0);
	}

	// ----------------------------------------------------------------
	// Function:	ResetInstrument
	// Description:	N/A
	// ----------------------------------------------------------------
	void ResetInstrument()
	{
		RetrigVolume();
		RetrigEnvelopeVibrato();
	}

	// ----------------------------------------------------------------
	// Function:	RetrigEnvelopeVibrato
	// Description:	Retrig effect waveforms, envelopes, fade out and auto vibrato
	// ----------------------------------------------------------------
	void RetrigEnvelopeVibrato()
	{
		// Retrig vibrato wave form
		if (!(m_VibratoControl & 4))
			m_VibratoPosition = 32;

		// Retrig tremolo wave form
		if (!(m_TremoloControl & 4))
			m_TremoloPosition = 32;

		// Effects
		m_bTremorMute = true;
		m_TremorCount = 0;
		m_MultiRetrigTick = 0;

		// Instrument. FT2 keeps fading out with the speed of the instrument that retriggered
		const FModuleInstrument_FT2* pInstrument = GetActiveInstrument();
		m_FadeOutVolume = 0x8000;
		m_FadeOutSpeed = pInstrument != nullptr ? pInstrument->m_FadeOut : 0;
		m_bKeyOff = false;

		// FT2 only restarts the enabled envelopes and keeps their amplitude and slope
		if (pInstrument != nullptr && pInstrument->HasVolumeEnvelope())
			m_VolumeEnvelope.Retrig();
		if (pInstrument != nullptr && pInstrument->HasPanningEnvelope())
			m_PanningEnvelope.Retrig();

		// FT2 only retriggers the auto vibrato when the instrument has one
		if (pInstrument != nullptr && pInstrument->m_Vibrato.m_Depth > 0)
		{
			const int VibDepth = pInstrument->m_Vibrato.m_Depth;
			const int VibSweep = pInstrument->m_Vibrato.m_Sweep;

			m_InstVibPosition = 0;
			if (VibSweep > 0)
			{
				m_InstVibAmp = 0;
				m_InstVibSweep = uint16((VibDepth << 8) / VibSweep);
			}
			else
			{
				m_InstVibAmp = uint16(VibDepth << 8);
				m_InstVibSweep = 0;
			}
		}

		FlagMixerChange(F_MOD_MIXERCHANGE_VOLUME);
	}

	// ----------------------------------------------------------------
	// Function:	RetrigVolume
	// Description:	Reset volume and panning to the sample
	// ----------------------------------------------------------------
	void RetrigVolume()
	{
		// Volume and Pan
		SetVolumeAdd(0);

		if (GetActiveSample())
		{
			SetVolume(GetActiveSample()->m_Volume);

			if (HasSongFlag(FLAG_NO_PANNING_RESET) == false)
				SetPanning(GetActiveSample()->m_Panning);
		}
	}

	// ----------------------------------------------------------------
	// Function:	RaisePeriod
	// Description:	N/A
	// ----------------------------------------------------------------
	void RaisePeriod(int Delta)
	{
		F_ASSERT(Delta >= 0);

		// FT2 clamps as int16, so periods of 32768 and above are not clamped
		const uint16 NewPeriod = uint16(GetPeriod() + Delta);
		SetPeriod(int16(NewPeriod) > MAX_PERIOD - 1 ? MAX_PERIOD - 1 : NewPeriod);
	}

	// ----------------------------------------------------------------
	// Function:	LowerPeriod
	// Description:	N/A
	// ----------------------------------------------------------------
	void LowerPeriod(int Delta)
	{
		F_ASSERT(Delta >= 0);

		// FT2 clamps as int16, so periods of 32768 and above are clamped to 1
		const uint16 NewPeriod = uint16(GetPeriod() - Delta);
		SetPeriod(int16(NewPeriod) < 1 ? 1 : NewPeriod);
	}

	// ----------------------------------------------------------------
	// Function:	InitVolumeSlide
	// Description:	N/A
	// ----------------------------------------------------------------
	void InitVolumeSlide(int8 UpSpeed, int8 DownSpeed)
	{
		if (UpSpeed)
			m_VolumeSlideSpeed = UpSpeed;
		else if (DownSpeed)
			m_VolumeSlideSpeed = -DownSpeed;
	}

	// ----------------------------------------------------------------
	// Function:	UpdateVolumeSlide
	// Description:	N/A
	// ----------------------------------------------------------------
	void UpdateVolumeSlide()
	{
		SetVolume(GetVolume() + m_VolumeSlideSpeed);
	}

	// ----------------------------------------------------------------
	// Function:	InitGlobalVolumeSlide
	// Description:	N/A
	// ----------------------------------------------------------------
	void InitGlobalVolumeSlide(int8 UpSpeed, int8 DownSpeed)
	{
		if (UpSpeed)
			m_GlobalVolumeSlideSpeed = UpSpeed;
		else if (DownSpeed)
			m_GlobalVolumeSlideSpeed = -DownSpeed;
	}

	// ----------------------------------------------------------------
	// Function:	UpdateGlobalVolumeSlide
	// Description:	N/A
	// ----------------------------------------------------------------
	void UpdateGlobalVolumeSlide(FModuleState* pState)
	{
		m_pSequencer->SetGlobalVolume(pState->GetGlobalVolume() + m_GlobalVolumeSlideSpeed);
	}

	// ----------------------------------------------------------------
	// Function:	InitPanSlide
	// Description:	N/A
	// ----------------------------------------------------------------
	void InitPanSlide(int8 RightSpeed, int8 LeftSpeed)
	{
		if (RightSpeed)
			m_PanSlideSpeed = RightSpeed;
		else if (LeftSpeed)
			m_PanSlideSpeed = -LeftSpeed;
	}

	// ----------------------------------------------------------------
	// Function:	UpdatePanSlide
	// Description:	N/A
	// ----------------------------------------------------------------
	void UpdatePanSlide()
	{
		SetPanning(GetPanning() + m_PanSlideSpeed);
	}

	// ----------------------------------------------------------------
	// Function:	InitPortaUp
	// Description:	N/A
	// ----------------------------------------------------------------
	void InitPortaUp(uint8 Speed)
	{
		if (Speed)
			m_PortaUpSpeed = int16(Speed) << 2;
	}

	// ----------------------------------------------------------------
	// Function:	UpdatePortaUp
	// Description:	N/A
	// ----------------------------------------------------------------
	void UpdatePortaUp()
	{
		LowerPeriod(m_PortaUpSpeed);
		SetPeriodAdd(0); // Disables volume column vibrato
	}

	// ----------------------------------------------------------------
	// Function:	InitPortaDown
	// Description:	N/A
	// ----------------------------------------------------------------
	void InitPortaDown(uint8 Speed)
	{
		if (Speed)
			m_PortaDownSpeed = int16(Speed) << 2;
	}

	// ----------------------------------------------------------------
	// Function:	UpdatePortaDown
	// Description:	N/A
	// ----------------------------------------------------------------
	void UpdatePortaDown()
	{
		RaisePeriod(m_PortaDownSpeed);
		SetPeriodAdd(0); // Disables volume column vibrato
	}

	// ----------------------------------------------------------------
	// Function:	InitTonePorta
	// Description:	N/A
	// ----------------------------------------------------------------
	void InitTonePorta(int NotePeriod, int Speed)
	{
		// FT2 keeps the target and direction when the row has no note
		if (NotePeriod)
		{
			m_TonePortaPeriodTarget = int16(NotePeriod);

			if (NotePeriod == GetPeriod())
				m_TonePortaDirection = 0;
			else if (NotePeriod > GetPeriod())
				m_TonePortaDirection = 1;
			else
				m_TonePortaDirection = -1;
		}

		if (Speed)
			m_TonePortaSpeed = int16(Speed) << 2;
	}

	// ----------------------------------------------------------------
	// Function:	UpdateTonePorta
	// Description:	N/A
	// ----------------------------------------------------------------
	void UpdateTonePorta()
	{
		if (m_TonePortaDirection == 0)
			return;

		// FT2 slides from the current period and raises it from then on once the target is reached
		if (m_TonePortaDirection < 0)
		{
			const uint16 NewPeriod = uint16(GetPeriod() - m_TonePortaSpeed);
			if (int16(NewPeriod) <= m_TonePortaPeriodTarget)
			{
				m_TonePortaDirection = 1;
				SetPeriod(m_TonePortaPeriodTarget);
			}
			else
			{
				SetPeriod(NewPeriod);
			}
		}
		else
		{
			const uint16 NewPeriod = uint16(GetPeriod() + m_TonePortaSpeed);
			SetPeriod(NewPeriod >= m_TonePortaPeriodTarget ? m_TonePortaPeriodTarget : NewPeriod);
		}

		// FT2 replaces the output period on every slide tick and glissando snaps it to a note. It stays until another effect replaces it
		SetPeriodAdd(m_GlissandoControl ? ComputeArpeggioPeriod(GetPeriod(), 0) - GetPeriod() : 0);
	}

	// ----------------------------------------------------------------
	// Function:	DoFinePortaUp
	// Description:	N/A
	// ----------------------------------------------------------------
	void DoFinePortaUp(uint8 Speed)
	{
		if (Speed)
			m_FinePortaUpSpeed = uint8(Speed << 2);

		LowerPeriod(m_FinePortaUpSpeed);
		SetPeriodAdd(0); // FT2 also replaces the output period
	}

	// ----------------------------------------------------------------
	// Function:	DoFinePortaDown
	// Description:	N/A
	// ----------------------------------------------------------------
	void DoFinePortaDown(uint8 Speed)
	{
		if (Speed)
			m_FinePortaDownSpeed = uint8(Speed << 2);

		RaisePeriod(m_FinePortaDownSpeed);
		SetPeriodAdd(0); // FT2 also replaces the output period
	}

	// ----------------------------------------------------------------
	// Function:	DoExtraFinePortaUp
	// Description:	N/A
	// ----------------------------------------------------------------
	void DoExtraFinePortaUp(uint8 Speed)
	{
		if (Speed)
			m_ExtraFinePortaUpSpeed = Speed;

		LowerPeriod(m_ExtraFinePortaUpSpeed);
		SetPeriodAdd(0); // FT2 also replaces the output period
	}

	// ----------------------------------------------------------------
	// Function:	DoExtraFinePortaDown
	// Description:	N/A
	// ----------------------------------------------------------------
	void DoExtraFinePortaDown(uint8 Speed)
	{
		if (Speed)
			m_ExtraFinePortaDownSpeed = Speed;

		RaisePeriod(m_ExtraFinePortaDownSpeed);
		SetPeriodAdd(0); // FT2 also replaces the output period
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
	// Function:	KeyOff
	// Description:	Release the sustain and cut the volume when there is no volume envelope
	// ----------------------------------------------------------------
	void KeyOff()
	{
		const FModuleInstrument_FT2* pInstrument = GetActiveInstrument();
		if (pInstrument != nullptr)
		{
			// FT2 bug: the panning envelope counter is stopped when the panning envelope is off
			if (!pInstrument->HasPanningEnvelope())
				m_PanningEnvelope.KeyOff(pInstrument->m_PanningEnvelope);

			if (pInstrument->HasVolumeEnvelope())
				m_VolumeEnvelope.KeyOff(pInstrument->m_VolumeEnvelope);
			else
				SetVolume(0);
		}

		m_bKeyOff = true;
	}

	// ----------------------------------------------------------------
	// Function:	DoNoteDelay
	// Description:	Trigger the delayed note on its tick
	// ----------------------------------------------------------------
	void DoNoteDelay(FModuleState* pState, int Delay)
	{
		if (pState->GetTick() != Delay)
			return;

		// FT2 triggers the note without effects or tone portamento and uses the last note when there is none
		if (IsKeyOffNote())
		{
			KeyOff();
		}
		else if (m_Note.m_NoteNumber != -1 || m_LastNoteNumber != -1)
		{
			HandleNewNote(m_Note.m_NoteNumber != -1 ? m_Note.m_NoteNumber : m_LastNoteNumber, false);
		}

		if (m_Note.m_iInstrument != -1)
			RetrigVolume();

		// FT2 retriggers envelopes even after key off
		RetrigEnvelopeVibrato();

		// Only volume and panning are set from the volume column
		const uint8 VolumeColumn = m_Note.m_VolumeColumn;
		if (VolumeColumn >= 0x10 && VolumeColumn <= 0x50)
		{
			SetVolume(VolumeColumn - 0x10);
		}
		else if (VolumeColumn >> 4 == VOLCOL_SET_PANNING_POSITION)
		{
			// FT2 bug: without an instrument number or a panning envelope the mixer doesn't hear the panning of a key-off note until the next note or panning slide, so aamp drops it
			const FModuleInstrument_FT2* pInstrument = GetActiveInstrument();
			if (!IsKeyOffNote() || m_Note.m_iInstrument != -1 || (pInstrument != nullptr && pInstrument->HasPanningEnvelope()))
				SetPanning((VolumeColumn & 0xF) << 4);
		}
	}

	// ----------------------------------------------------------------
	// Function:	DoFineVolumeSlide
	// Description:	N/A
	// ----------------------------------------------------------------
	void DoFineVolumeSlide(int8 Speed)
	{
		SetVolume(GetVolume() + Speed);
	}

	// ----------------------------------------------------------------
	// Function:	DoArpeggio
	// Description:	N/A
	// ----------------------------------------------------------------
	void DoArpeggio(FModuleState* pState)
	{
		if (!GetActiveSample())
			return;

		const int Note0 = m_Note.GetEffectParamX();
		const int Note1 = m_Note.GetEffectParamY();

		int Tick = pState->GetSpeed() - pState->GetTick();

		// LUT overflow emulation
		if (Tick == 16)
			Tick = 0;
		else if (Tick > 16)
			Tick = 2;
		else
			Tick %= 3;

		switch (Tick)
		{
			case 0:
				SetPeriodAdd(0);
				break;
			case 1:
				SetPeriodAdd(ComputeArpeggioPeriod(GetPeriod(), Note0) - GetPeriod());
				break;
			case 2:
				SetPeriodAdd(ComputeArpeggioPeriod(GetPeriod(), Note1) - GetPeriod());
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
		// FT2 scales the magnitude of the wave and applies the sign afterwards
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

		Vibrato = Vibrato * m_VibratoDepth >> 5;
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
		// FT2 scales the magnitude of the wave and applies the sign afterwards
		int Tremolo;
		switch (m_TremoloControl & 3)
		{
			case 0: // Sine
				Tremolo = FModuleUtil::ms_aVibratoSineTable[m_TremoloPosition & 31];
				break;

			case 1: // Ramp down
				// FT2 flips the ramp from the vibrato position instead of the tremolo position
				Tremolo = (m_TremoloPosition & 31) << 3;
				if (m_VibratoPosition < 32)
					Tremolo = 255 - Tremolo;
				break;

			default: // Square
				Tremolo = 255;
				break;
		}

		Tremolo = Tremolo * m_TremoloDepth >> 6;
		SetVolumeAdd(m_TremoloPosition < 32 ? -Tremolo : Tremolo);

		m_TremoloPosition = (m_TremoloPosition + m_TremoloSpeed) & 63;
	}

	// ----------------------------------------------------------------
	// Function:	DoSampleOffset
	// Description:	N/A
	// ----------------------------------------------------------------
	void DoSampleOffset(int SampleOffset)
	{
		// FT2 only updates the offset memory when a note starts, so not on a key-off note or a tone portamento row
		if (!GetActiveSample() || m_Note.m_NoteNumber == -1 || IsKeyOffNote() || IsTonePortamento())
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
	// Function:	InitMultiRetrig
	// Description:	N/A
	// ----------------------------------------------------------------
	void InitMultiRetrig(uint8 Vol, uint8 Rate)
	{
		if (Vol)
			m_MultiRetrigVol = Vol;

		if (Rate)
			m_MultiRetrigRate = Rate;

		// FT2 only counts tick 0 when its tick 0 volume column effect leaves the volume column byte at zero
		const uint8 VolumeColumn = m_Note.m_VolumeColumn;
		bool bCountTick = false;
		switch (VolumeColumn >> 4)
		{
			// Empty or set volume
			case 0x0:
			case 0x1:
			case VOLCOL_SET_VIBRATO_SPEED:
			case VOLCOL_SET_PANNING_POSITION:
				bCountTick = (VolumeColumn & 0xF) == 0;
				break;

			// The volume column byte becomes the new volume
			case VOLCOL_FINE_VOLUME_SLIDE_DOWN:
			case VOLCOL_FINE_VOLUME_SLIDE_UP:
				bCountTick = GetVolume() == 0;
				break;
		}

		if (bCountTick)
			UpdateMultiRetrig();
	}

	// ----------------------------------------------------------------
	// Function:	UpdateMultiRetrig
	// Description:	N/A
	// ----------------------------------------------------------------
	void UpdateMultiRetrig()
	{
		if (++m_MultiRetrigTick >= m_MultiRetrigRate)
		{
			m_MultiRetrigTick = 0;

			RetrigNote();

			if (m_MultiRetrigVol)
			{
				int NewVolume = GetVolume();

				switch (m_MultiRetrigVol)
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
						NewVolume = (NewVolume >> 1) + (NewVolume >> 3) + (NewVolume >> 4);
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

			// FT2 applies the set volume or set panning of the volume column again
			const uint8 VolumeColumn = m_Note.m_VolumeColumn;
			if (VolumeColumn >= 0x10 && VolumeColumn <= 0x50)
				SetVolume(VolumeColumn - 0x10);
			else if (VolumeColumn >> 4 == VOLCOL_SET_PANNING_POSITION)
				SetPanning((VolumeColumn & 0xF) << 4);
		}
	}

	// ----------------------------------------------------------------
	// Function:	InitTremor
	// Description:	N/A
	// ----------------------------------------------------------------
	void InitTremor(uint8 OnTime, uint8 OffTime)
	{
		if (OnTime || OffTime)
		{
			m_TremorOn = OnTime;
			m_TremorOff = OffTime;
		}
	}

	// ----------------------------------------------------------------
	// Function:	UpdateTremor
	// Description:	N/A
	// ----------------------------------------------------------------
	void UpdateTremor()
	{
		// FT2 counts each phase down from the time read when the phase starts
		if (m_TremorCount == 0)
		{
			m_bTremorMute = !m_bTremorMute;
			m_TremorCount = m_bTremorMute ? m_TremorOff : m_TremorOn;
		}
		else
		{
			m_TremorCount--;
		}

		SetMuted(m_bTremorMute);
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
		const int v = m_Note.m_VolumeColumn;

		// FT2 plays the note on an E90 row and only runs the volume column tone portamento on the later ticks
		const bool bRetrig = c == EFFECT_E_COMMANDS && m_Note.m_EffectParam == 0x90;
		return c == EFFECT_TONE_PORTA || c == EFFECT_VOLSLIDE_TONE_PORTA || ((v >> 4) == VOLCOL_TONE_PORTA && !bRetrig);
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
	// Function:	IsKeyOffNote
	// Description:	N/A
	// ----------------------------------------------------------------
	bool IsKeyOffNote() const
	{
		return m_Note.m_NoteNumber == F_MOD_NOTE_KEY_OFF;
	}

	// ----------------------------------------------------------------
	// Function:	IsKeyOffEffect
	// Description:	K00 on tick 0, which FT2 ignores with volume column tone portamento
	// ----------------------------------------------------------------
	bool IsKeyOffEffect() const
	{
		return m_Note.m_Effect == EFFECT_KEY_OFF && m_Note.m_EffectParam == 0 && !IsTonePortamento();
	}

private:
	// ----------------------------------------------------------------
	// Function:	GetActiveInstrument
	// Description:	Returns the active instrument, which is an FT2 instrument in an FT2 song
	// ----------------------------------------------------------------
	const FModuleInstrument_FT2* GetActiveInstrument() const
	{
		return static_cast<const FModuleInstrument_FT2*>(FModuleChannel::GetActiveInstrument());
	}

	// ----------------------------------------------------------------
	// Function:	GetSong
	// Description:	Returns the song, which is an FT2 song in the FT2 replayer
	// ----------------------------------------------------------------
	const FModuleSong_FT2* GetSong() const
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
	FModuleSequencer_FT2* m_pSequencer;	// Song flow shared by all channels
	int32 m_SampleOffset = 0;
	int32 m_PatternRepeatStart = 0;
	int32 m_PatternRepeatCount = -1;
	int16 m_PortaUpSpeed = 0;
	int16 m_PortaDownSpeed = 0;
	int16 m_TonePortaSpeed = 0;
	int16 m_TonePortaPeriodTarget = 0;
	uint8 m_FinePortaUpSpeed = 0;
	uint8 m_FinePortaDownSpeed = 0;
	uint8 m_ExtraFinePortaUpSpeed = 0;
	uint8 m_ExtraFinePortaDownSpeed = 0;
	uint8 m_GlissandoControl = 0;
	uint8 m_VibratoPosition = 32;
	uint8 m_VibratoControl = 0;
	uint8 m_VibratoSpeed = 0;
	uint8 m_VibratoDepth = 0;
	uint8 m_TremoloPosition = 32;
	uint8 m_TremoloControl = 0;
	uint8 m_TremoloSpeed = 0;
	uint8 m_TremoloDepth = 0;
	uint8 m_MultiRetrigTick = 0;
	uint8 m_MultiRetrigRate = 1;
	uint8 m_MultiRetrigVol = 0;
	bool m_bTremorMute = true;			// Starts muted with no ticks left so the first tremor tick unmutes
	uint8 m_TremorCount = 0;
	uint8 m_TremorOn = 0;
	uint8 m_TremorOff = 0;
	int8 m_TonePortaDirection = 0;		// 1 raises the period, -1 lowers it and 0 stops tone portamento
	int8 m_VolumeSlideSpeed = 0;
	uint8 m_FineVolumeSlideUpSpeed = 0;
	uint8 m_FineVolumeSlideDownSpeed = 0;
	int8 m_GlobalVolumeSlideSpeed = 0;
	uint8 m_GlobalVolume = 64;			// Global volume read when the channel was last processed
	int8 m_PanSlideSpeed = 0;
	int8 m_LastFineTune = 0;
	int8 m_LastNoteNumber = -1;			// Last triggered note, used by retriggers and note delays without a note
	uint8 m_PrevEffect = 0;				// Effect of the previous row
	uint8 m_PrevEffectParam = 0;		// Effect parameter of the previous row

	// Instrument Envelope & Vibrato
	bool m_bKeyOff = true;				// FT2 zeroes its channels once when it starts, so a channel is keyed off and faded out until an instrument triggers
	LEnvelopeState m_VolumeEnvelope;
	LEnvelopeState m_PanningEnvelope;
	uint8 m_EnvelopeVolume = 64;		// 0 - 64, FT2 keeps up to 255 from a point above 64
	int16 m_EnvelopePanning = 32 << 8;	// 0 - 64 in 8.8 fixed point, FT2 keeps any value from a point above 64
	uint8 m_InstVibPosition = 0;
	uint16 m_InstVibAmp = 0;			// Amplitude in 8.8 fixed point
	uint16 m_InstVibSweep = 0;			// Amplitude step per tick while sweeping
	uint16 m_FadeOutVolume = 0;			// 0x0 - 0x8000
	uint16 m_FadeOutSpeed = 0;			// Fade out per tick after key off
};

// ----------------------------------------------------------------
// Function:	Retrig
// Description:	N/A
// ----------------------------------------------------------------
inline void FModuleChannel_FT2::LEnvelopeState::Retrig()
{
	m_Counter = 0xFFFF;
	m_iPoint = 0;
}

// ----------------------------------------------------------------
// Function:	KeyOff
// Description:	N/A
// ----------------------------------------------------------------
inline void FModuleChannel_FT2::LEnvelopeState::KeyOff(const FModuleInstrument::LEnvelope& Envelope)
{
	const uint16 X = Envelope.m_aPoints[m_iPoint].x;
	if (m_Counter >= X)
		m_Counter = uint16(X - 1);
}

// ----------------------------------------------------------------
// Function:	SetPosition
// Description:	N/A
// ----------------------------------------------------------------
inline void FModuleChannel_FT2::LEnvelopeState::SetPosition(const FModuleInstrument::LEnvelope& Envelope, const int Tick)
{
	const FModuleInstrument::LEnvelopePoint* aPoints = Envelope.m_aPoints;
	m_Counter = uint16(Tick - 1);

	// Find the point before the first point past the tick. FT2 compares the ticks signed and never compares with the first point
	int iPoint = 0;
	bool bStopAtPoint = true;
	for (int i = 1; i < Envelope.m_nPoints; i++)
	{
		if (Tick < int16(aPoints[i].x))
		{
			iPoint = i - 1;

			// FT2 keeps the amplitude and slope when the tick is on the point and stops at the point when the ticks don't increase
			const int16 PointTick = int16(Tick - int16(aPoints[iPoint].x));
			if (PointTick == 0)
			{
				bStopAtPoint = false;
			}
			else if (int16(aPoints[i].x) > int16(aPoints[iPoint].x))
			{
				m_Slope = int16((int8(aPoints[i].y - aPoints[iPoint].y) << 8) / int16(aPoints[i].x - aPoints[iPoint].x));
				m_Amplitude = int16(m_Slope * int16(PointTick - 1) + (int8(aPoints[iPoint].y) << 8));
				iPoint = i;
				bStopAtPoint = false;
			}

			break;
		}

		iPoint = i;
	}

	if (bStopAtPoint)
	{
		m_Slope = 0;
		m_Amplitude = int16(int8(aPoints[iPoint].y) << 8);
	}

	m_iPoint = uint8(iPoint);
}

// ----------------------------------------------------------------
// Function:	Tick
// Description:	N/A
// ----------------------------------------------------------------
inline int16 FModuleChannel_FT2::LEnvelopeState::Tick(const FModuleInstrument::LEnvelope& Envelope, const bool bSustainActive)
{
	const FModuleInstrument::LEnvelopePoint* aPoints = Envelope.m_aPoints;
	const bool bSustain = Envelope.m_Flags & FModuleInstrument::ENVELOPE_FLAG_SUSTAIN;

	if (++m_Counter == aPoints[m_iPoint].x)
	{
		int iPoint = m_iPoint;
		m_Amplitude = int16(int8(aPoints[iPoint].y) << 8);

		// Loop. FT2 leaves the loop after key off when the sustain point is on the loop end
		if ((Envelope.m_Flags & FModuleInstrument::ENVELOPE_FLAG_LOOP) && iPoint == Envelope.m_iLoopEnd && (!bSustain || iPoint != Envelope.m_iSustainStart || bSustainActive))
		{
			iPoint = Envelope.m_iLoopStart;
			m_Counter = aPoints[iPoint].x;
			m_Amplitude = int16(int8(aPoints[iPoint].y) << 8);
		}

		// Run toward the next point unless there is none or the sustain point holds
		m_Slope = 0;
		if (iPoint + 1 < Envelope.m_nPoints && !(bSustain && bSustainActive && iPoint == Envelope.m_iSustainStart))
		{
			m_iPoint = uint8(iPoint + 1);
			if (int16(aPoints[iPoint + 1].x) > int16(aPoints[iPoint].x))
			{
				m_Slope = int16((int8(aPoints[iPoint + 1].y - aPoints[iPoint].y) << 8) / int16(aPoints[iPoint + 1].x - aPoints[iPoint].x));

				// FT2 doesn't range check the value of the point it runs from
				return m_Amplitude;
			}
		}
	}

	m_Amplitude = int16(m_Amplitude + m_Slope);

	// FT2 tests the high byte unsigned and holds a value above 64 at 64 or at 0 when it went below 0
	const uint8 HighByte = uint8(uint16(m_Amplitude) >> 8);
	if (HighByte <= 64)
		return m_Amplitude;

	m_Slope = 0;

	return int16(HighByte <= 160 ? 64 << 8 : 0);
}
