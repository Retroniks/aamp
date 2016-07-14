// ----------------------------------------------------------------
// File: mod_channel_ft2.h
//
// Todo: Emulate FT2 E60 bug
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/math/math.h>
#include "mod_channel.h"
#include "mod_util.h"

// ----------------------------------------------------------------
// Class:		FModuleChannel_FT2
// Description: Fast Tracker II emulation
// ----------------------------------------------------------------
class FModuleChannel_FT2 : public FModuleChannel
{
public:
	enum
	{
		FLAG_LINEAR_FREQUENCY_TABLE			= F_BIT(0),	// Linear period scale, if not set Amiga scale is assumed
		FLAG_NO_PANNING_RESET				= F_BIT(1),	// Used when playing .MOD with Fast Tracker II emulation

		VOLCOL_VOLUME_SLIDE_DOWN			= 0x6,
		VOLCOL_VOLUME_SLIDE_UP				= 0x7,
		VOLCOL_FINE_VOLUME_SLIDE_DOWN		= 0x8,
		VOLCOL_FINE_VOLUME_SLIDE_UP			= 0x9,
		VOLCOL_SET_VIBRATO_SPEED			= 0xA,
		VOLCOL_VIBRATO						= 0xB,
		VOLCOL_SET_PANNING_POSITION			= 0xC,
		VOLCOL_PANNING_SLIDE_LEFT			= 0xD,
		VOLCOL_PANNING_SLIDE_RIGHT			= 0xE,
		VOLCOL_TONE_PORTA					= 0xF,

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
		EFFECT_EXTRA_FINE_PORTA				= 0x21,
		EFFECT_EXTRA_FINE_PORTA_UP			= 0x1,
		EFFECT_EXTRA_FINE_PORTA_DOWN		= 0x2,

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
	// Description: N/A
	// ----------------------------------------------------------------
	FModuleChannel_FT2()
	{
		m_SampleOffset = 0;
		m_TrigPeriod = -1;
		m_PatternRepeatStart = 0;
		m_PatternRepeatCount = -1;
		m_PortaUpSpeed = 0;
		m_PortaDownSpeed = 0;
		m_TonePortaSpeed = 0;
		m_TonePortaPeriod = 0;
		m_TonePortaPeriodTarget = 0;
		m_FinePortaUpSpeed = 0;
		m_FinePortaDownSpeed = 0;
		m_ExtraFinePortaUpSpeed = 0;
		m_ExtraFinePortaDownSpeed = 0;
		m_GlissandoControl = 0;
		m_GlissandoPeriod = 0;
		m_GlissandoCachedNote = 0;
		m_VibratoPosition = 32;
		m_VibratoControl = 0;
		m_VibratoSpeed = 0;
		m_VibratoDepth = 0;
		m_TremoloPosition = 32;
		m_TremoloControl = 0;
		m_TremoloSpeed = 0;
		m_TremoloDepth = 0;
		m_MultiRetrigTick = 0;
		m_MultiRetrigRate = 1;
		m_MultiRetrigVol = 0;
		m_TremorTick = 0;
		m_TremorOn = 1;
		m_TremorOff = 1;
		m_VolumeSlideSpeed = 0;
		m_FineVolumeSlideSpeed = 0;
		m_GlobalVolumeSlideSpeed = 0;
		m_PanSlideSpeed = 0;
		m_LastFineTune = 0;

		ResetInstrument();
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

		int Period = 0;

		// Instrument number
		if (m_Note.m_iInstrument != -1)
			m_iLastInstrument = m_Note.m_iInstrument;

		// Note number
		if (m_Note.m_NoteNumber != -1 && m_Note.m_NoteNumber != F_MOD_NOTE_KEY_OFF)
			Period = HandleNewNote();

		// Handle Key Off
		if (IsKeyOff())
		{
			if (m_pInstrument && !m_pInstrument->HasVolumeEnvelope())
				SetVolume(0);

			if (m_Note.m_iInstrument != -1)
				ResetInstrumentOnKeyOff();

			// Weird note delay behavior by FT2
			if (pFlow->GetTick() > 0)
			{
				if (m_pInstrument && !m_pInstrument->HasVolumeEnvelope())
					m_bKeyOff = true;
			}
			else
				m_bKeyOff = true;
		}
		else if (m_Note.m_iInstrument != -1)
			ResetInstrument();

		// Effects
		InitEffects(pFlow, Period);
	}

	// ----------------------------------------------------------------
	// Function:	HandleNewNote
	// Description: N/A
	// ----------------------------------------------------------------
	int HandleNewNote()
	{
		const bool bTonePorta = IsTonePortamento();

		if (!bTonePorta)
		{
			if (!IsValidNote(m_iLastInstrument, m_Note.m_NoteNumber))
			{
				StopVoice();
				return 0;
			}

			// Update instrument and sample
			m_pInstrument = &m_pSong->GetInstrument(m_iLastInstrument);
			m_iLastSample = m_pInstrument->GetSampleIndexForNote(m_Note.m_NoteNumber);
			m_pSample = &m_pInstrument->GetSample(m_iLastSample);

			// Clamp envelope positions
			m_InstVolEnvelopePosition = FMin((int)m_InstVolEnvelopePosition, m_pInstrument->m_VolumeEnvelope.m_TableSize - 1);
			m_InstPanEnvelopePosition = FMin((int)m_InstPanEnvelopePosition, m_pInstrument->m_PanningEnvelope.m_TableSize - 1);

			// Update fine-tune
			if (m_Note.m_Effect == EFFECT_E_COMMANDS && m_Note.GetEffectParam0() == EFFECT_E_SET_FINETUNE)
				m_LastFineTune = int8((m_Note.GetEffectParam1() << 4) - 128);
			else
				m_LastFineTune = int8(m_pSample->m_FineTune);
		}

		if (m_pSample)
		{
			const int AbsoluteNoteNumber = GetAbsoluteNoteNumber(m_Note.m_NoteNumber);
			const int Period = ComputeNotePeriod(AbsoluteNoteNumber, m_LastFineTune);

			if (!IsValidNote(m_iLastInstrument, m_Note.m_NoteNumber))
				return Period;

			if (!bTonePorta)
			{
				// Trig note
				SetPeriod(Period);
				SetPeriodAdd(0);
				RetrigVoice();

				m_TrigPeriod = Period;
				m_GlissandoCachedNote = AbsoluteNoteNumber;

				////if (m_TonePortaPeriod > Period)
				////if (m_TonePortaPeriod != m_TonePortaPeriodTarget || m_TonePortaPeriod > Period)
				//if (m_TonePortaPeriod == m_TonePortaPeriodTarget)
				//	m_TonePortaPeriod = Period;
			}

			return Period;
		}

		return ComputeNotePeriod(m_Note.m_NoteNumber, m_LastFineTune);
	}

	// ----------------------------------------------------------------
	// Function:	InitEffects
	// Description: Only on tick 0
	// ----------------------------------------------------------------
	void InitEffects(FModuleFlowState* pFlow, int Period)
	{
		ResetPeriodAdd();

		const uint8 Effect			= m_Note.m_Effect;
		const uint8 EffectParam		= m_Note.m_EffectParam;
		const uint8 EffectParam0	= EffectParam >> 4;
		const uint8 EffectParam1	= EffectParam & 0xF;
		const uint8 VolumeColumn	= m_Note.m_VolumeColumn;

		if (VolumeColumn >= 0x10 && VolumeColumn <= 0x50)
			SetVolume(VolumeColumn - 0x10);
		else if (VolumeColumn)
		{
			int VolumeColumnParam = VolumeColumn & 0xF;

			switch (VolumeColumn >> 4)
			{
				case VOLCOL_VOLUME_SLIDE_DOWN:
					InitVolumeSlide(pFlow, -VolumeColumnParam, false);
					break;

				case VOLCOL_VOLUME_SLIDE_UP:
					InitVolumeSlide(pFlow, VolumeColumnParam, false);
					break;

				case VOLCOL_FINE_VOLUME_SLIDE_DOWN:
					DoFineVolumeSlide(-VolumeColumnParam);
					break;

				case VOLCOL_FINE_VOLUME_SLIDE_UP:
					DoFineVolumeSlide(VolumeColumnParam);
					break;

				case VOLCOL_SET_VIBRATO_SPEED:
					InitVibrato(pFlow, VolumeColumnParam, 0);
					break;

				case VOLCOL_VIBRATO:
					InitVibrato(pFlow, 0, VolumeColumnParam);
					break;

				case VOLCOL_SET_PANNING_POSITION:
					SetPanning((VolumeColumnParam << 4) + 8);
					break;

				case VOLCOL_PANNING_SLIDE_LEFT:
					InitPanSlide(pFlow, -VolumeColumnParam);
					break;

				case VOLCOL_PANNING_SLIDE_RIGHT:
					InitPanSlide(pFlow, VolumeColumnParam);
					break;

				case VOLCOL_TONE_PORTA:
					InitTonePorta(Period, VolumeColumnParam << 4);
					break;
			}
		}

		if (Effect != 0 || EffectParam != 0)
		{
			switch (m_Note.m_Effect)
			{
				case EFFECT_PORTA_UP:
					InitPortaUp(pFlow, EffectParam);
					break;

				case EFFECT_PORTA_DOWN:
					InitPortaDown(pFlow, EffectParam);
					break;

				case EFFECT_TONE_PORTA:
					InitTonePorta(Period, EffectParam);
					break;

				case EFFECT_VIBRATO:
					InitVibrato(pFlow, EffectParam0, EffectParam1);
					break;

				case EFFECT_VOLSLIDE_TONE_PORTA:
				case EFFECT_VOLSLIDE_VIBRATO:
				case EFFECT_VOLUME_SLIDE:
				{
					SetVolumeAdd(0);

					const int UpSpeed = EffectParam0;
					const int DownSpeed = EffectParam1;

					if (UpSpeed)
						InitVolumeSlide(pFlow, UpSpeed, true);
					else
						InitVolumeSlide(pFlow, -DownSpeed, true);

					break;
				}

				case EFFECT_TREMOLO:
					InitTremolo(pFlow, EffectParam0, EffectParam1);
					break;

				case EFFECT_SET_PANNING:
					SetPanning(EffectParam);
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
							DoFinePortaUp(EffectParam1);
							break;

						case EFFECT_E_FINE_PORTA_DOWN:
							DoFinePortaDown(EffectParam1);
							break;

						case EFFECT_E_SET_GLISSANDO_CTRL:
							m_GlissandoControl = EffectParam1;
							FlagMixerChange(F_MOD_MIXERCHANGE_PERIOD);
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
							{
								SetPeriod(m_TrigPeriod);
								RetrigVoice();
							}
							break;

						case EFFECT_E_FINE_VOLSLIDE_UP:
							SetVolumeAdd(0);
							DoFineVolumeSlide(EffectParam1);
							break;

						case EFFECT_E_FINE_VOLSLIDE_DOWN:
							SetVolumeAdd(0);
							DoFineVolumeSlide(-EffectParam1);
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

				case EFFECT_SET_GLOBAL_VOLUME:
					pFlow->SetGlobalVolume(EffectParam);
					break;

				case EFFECT_GLOBAL_VOLUME_SLIDE:
				{
					const int UpSpeed = EffectParam0;
					const int DownSpeed = EffectParam1;

					if (UpSpeed)
						InitGlobalVolumeSlide(UpSpeed);
					else
						InitGlobalVolumeSlide(-DownSpeed);

					break;
				}

				case EFFECT_SET_ENVELOPE_POSITION:
					if (m_pInstrument)
						m_InstVolEnvelopePosition = FMin((int)EffectParam, m_pInstrument->m_VolumeEnvelope.m_TableSize - 1);
					break;

				case EFFECT_PANNING_SLIDE:
				{
					const int RightSpeed = EffectParam0;
					const int LeftSpeed = EffectParam1;

					if (RightSpeed)
						InitPanSlide(pFlow, RightSpeed);
					else
						InitPanSlide(pFlow, -LeftSpeed);

					break;
				}

				case EFFECT_MULTI_RETRIG:
					InitMultiRetrig(EffectParam0, EffectParam1);
					break;

				case EFFECT_TREMOR:
					SetVolumeAdd(0);
					InitTremor(EffectParam0, EffectParam1);
					break;

				case EFFECT_EXTRA_FINE_PORTA:
					switch (EffectParam0)
					{
						case EFFECT_EXTRA_FINE_PORTA_UP:
							DoExtraFinePortaUp(EffectParam1);
							break;

						case EFFECT_EXTRA_FINE_PORTA_DOWN:
							DoExtraFinePortaDown(EffectParam1);
							break;
					}
					break;
			}
		}

		// Instrument
		ProcessInstrument();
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
		const uint8 VolumeColumn	= m_Note.m_VolumeColumn;

		const int Tick = pFlow->GetTick();

		if (VolumeColumn)
		{
			switch (VolumeColumn >> 4)
			{
				case VOLCOL_VOLUME_SLIDE_DOWN:
				case VOLCOL_VOLUME_SLIDE_UP:
					UpdateVolumeSlide();
					break;

				case VOLCOL_VIBRATO:
					UpdateVibrato();
					break;

				case VOLCOL_PANNING_SLIDE_LEFT:
				case VOLCOL_PANNING_SLIDE_RIGHT:
					UpdatePanSlide();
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
					DoArpeggio(Tick);
					break;

				case EFFECT_PORTA_UP:
					UpdatePortaUp();
					break;

				case EFFECT_PORTA_DOWN:
					UpdatePortaDown();
					break;

				case EFFECT_TONE_PORTA:
					UpdateTonePorta();
					break;

				case EFFECT_VIBRATO:
					UpdateVibrato();
					break;

				case EFFECT_VOLSLIDE_TONE_PORTA:
					UpdateVolumeSlide();
					UpdateTonePorta();
					break;

				case EFFECT_VOLSLIDE_VIBRATO:
					UpdateVolumeSlide();
					UpdateVibrato();
					break;

				case EFFECT_TREMOLO:
					UpdateTremolo();
					break;

				case EFFECT_VOLUME_SLIDE:
					UpdateVolumeSlide();
					break;

				case EFFECT_E_COMMANDS:
					switch (EffectParam0)
					{
						case EFFECT_E_RETRIG:
							if (EffectParam1 && Tick % EffectParam1 == 0)
							{
								SetPeriod(m_TrigPeriod);
								RetrigVoice();
							}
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

				case EFFECT_GLOBAL_VOLUME_SLIDE:
					UpdateGlobalVolumeSlide(pFlow);
					break;

				case EFFECT_PANNING_SLIDE:
					UpdatePanSlide();
					break;

				case EFFECT_MULTI_RETRIG:
					UpdateMultiRetrig();
					break;

				case EFFECT_TREMOR:
					UpdateTremor();
					break;
			}
		}

		// Instrument
		ProcessInstrument();
	}

	// ----------------------------------------------------------------
	// Function:	ProcessInstrument
	// Description: Envelopes, Fade Out, Vibrato
	// ----------------------------------------------------------------
	void ProcessInstrument()
	{
		if (!m_pInstrument)
			return;

		// Vibrato
		if (m_pInstrument->m_Vibrato.m_Rate && m_pInstrument->m_Vibrato.m_Depth)
		{
			ProcessInstrumentVibrato();
		}
		else
			SetPeriodInstrumentAdd(0);

		// Volume Fade Out
		if (m_bKeyOff && m_FadeOutVolume && m_pInstrument->m_FadeOut)
		{
			if (m_FadeOutVolume > m_pInstrument->m_FadeOut)
				m_FadeOutVolume -= m_pInstrument->m_FadeOut;
			else
				m_FadeOutVolume = 0;

			FlagMixerChange(F_MOD_MIXERCHANGE_VOLUME);
		}

		// Volume Envelope
		if (m_pInstrument->HasVolumeEnvelope())
			ProcessVolumeEnvelope();

		// Panning Envelope
		if (m_pInstrument->HasPanningEnvelope())
			ProcessPanningEnvelope();
	}

	// ----------------------------------------------------------------
	// Function:	ProcessInstrumentVibrato
	// Description: N/A
	// ----------------------------------------------------------------
	void ProcessInstrumentVibrato()
	{
		const int VibDepth = m_pInstrument->m_Vibrato.m_Depth;
		const int VibSweep = m_pInstrument->m_Vibrato.m_Sweep;
		const int VibRate  = m_pInstrument->m_Vibrato.m_Rate;

		int Depth = 0;

		switch (m_pInstrument->m_Vibrato.m_Type)
		{
				// Sine
			case 0:
				Depth = FModuleUtil::ms_aXMInstSinVibratoTable[m_InstVibPosition];
				break;

				// Square
			case 1:
				Depth = m_InstVibPosition < 128 ? 64 : -64;
				break;

				//
			case 2:
				Depth = (128 - ((m_InstVibPosition + 128) & 0xFF)) >> 1;
				break;

				//
			case 3:
				Depth = (128 - (((256 - m_InstVibPosition) + 128) & 0xFF)) >> 1;
				break;
		}

		Depth *= VibDepth;

		// Sweep
		if (VibSweep)
		{
			Depth = Depth * m_InstVibSweepPosition / VibSweep;

			if (m_InstVibSweepPosition < VibSweep)
				m_InstVibSweepPosition++;
		}

		// Position
		m_InstVibPosition = (m_InstVibPosition + VibRate) & 0xFF;

		SetPeriodInstrumentAdd(-Depth >> 6);
	}

	// ----------------------------------------------------------------
	// Function:	ProcessVolumeEnvelope
	// Description: N/A
	// ----------------------------------------------------------------
	void ProcessVolumeEnvelope()
	{
		const int Flags			= m_pInstrument->m_VolumeEnvelope.m_Flags;
		const int LoopStart		= m_pInstrument->m_VolumeEnvelope.m_LoopStart;
		const int LoopEnd		= m_pInstrument->m_VolumeEnvelope.m_LoopEnd;
		const int SustainPoint	= m_pInstrument->m_VolumeEnvelope.m_SustainPoint;
		const int TableSize		= m_pInstrument->m_VolumeEnvelope.m_TableSize;
		const uint8* pTable		= m_pInstrument->m_VolumeEnvelope.m_pTable;

		uint16& rPosition		= m_InstVolEnvelopePosition;

		// Loop End
		if ((Flags & FModuleInstrument::ENVELOPE_FLAG_LOOP) && rPosition == LoopEnd)
			rPosition = LoopStart;

		// Update volume
		const uint8 EnvelopeVolume = pTable[rPosition];
		if (m_EnvelopeVolume != EnvelopeVolume)
		{
			m_EnvelopeVolume = EnvelopeVolume;
			FlagMixerChange(F_MOD_MIXERCHANGE_VOLUME);
		}

		// Sustain
		if ((Flags & FModuleInstrument::ENVELOPE_FLAG_SUSTAIN) && !m_bKeyOff)
		{
			if (rPosition != SustainPoint)
				rPosition++;
		}
		else
			rPosition++;

		if (rPosition >= TableSize)
			rPosition = TableSize - 1;
	}

	// ----------------------------------------------------------------
	// Function:	ProcessPanningEnvelope
	// Description: N/A
	// ----------------------------------------------------------------
	void ProcessPanningEnvelope()
	{
		const int Flags			= m_pInstrument->m_PanningEnvelope.m_Flags;
		const int LoopStart		= m_pInstrument->m_PanningEnvelope.m_LoopStart;
		const int LoopEnd		= m_pInstrument->m_PanningEnvelope.m_LoopEnd;
		const int SustainPoint	= m_pInstrument->m_PanningEnvelope.m_SustainPoint;
		const int TableSize		= m_pInstrument->m_PanningEnvelope.m_TableSize;
		const uint8* pTable		= m_pInstrument->m_PanningEnvelope.m_pTable;

		uint16& rPosition		= m_InstPanEnvelopePosition;

		// Loop End
		if ((Flags & FModuleInstrument::ENVELOPE_FLAG_LOOP) && rPosition == LoopEnd)
			rPosition = LoopStart;

		// Update panning
		const uint8 EnvelopePanning = pTable[rPosition];
		if (m_EnvelopePanning != EnvelopePanning)
		{
			m_EnvelopePanning = EnvelopePanning;
			FlagMixerChange(F_MOD_MIXERCHANGE_PANNING);
		}

		// Sustain
		if ((Flags & FModuleInstrument::ENVELOPE_FLAG_SUSTAIN) && !m_bKeyOff)
		{
			if (rPosition != SustainPoint)
				rPosition++;
		}
		else
			rPosition++;

		if (rPosition >= TableSize)
			rPosition = TableSize - 1;
	}

	// ----------------------------------------------------------------
	// Function:	ComputeFinalVolume
	// Description: N/A
	// ----------------------------------------------------------------
	virtual int ComputeFinalVolume() const override
	{
		return m_FadeOutVolume * m_EnvelopeVolume * FClamp(GetVolume() + GetVolumeAdd(), 0, 64) >> 21;
	}

	// ----------------------------------------------------------------
	// Function:	ComputeFinalPanning
	// Description: N/A
	// ----------------------------------------------------------------
	virtual int ComputeFinalPanning() const override
	{
		return GetPanning() + ((m_EnvelopePanning - 32) * (128 - FMath::Abs(GetPanning() - 128)) >> 5);
	}

	// ----------------------------------------------------------------
	// Function:	ComputeFinalFrequency
	// Description: N/A
	// ----------------------------------------------------------------
	virtual int ComputeFinalFrequency() const override
	{
		const int Period = ComputeFinalPeriod();

		if (m_pSong->HasFormatFlag(FLAG_LINEAR_FREQUENCY_TABLE))
			return FModuleUtil::ms_aXMLinearFreqTable[Period % 768] >> (Period / 768);
		else
			return 8363*1712 / Period;
	}
	
	// ----------------------------------------------------------------
	// Function:	ComputeFinalPeriod
	// Description: N/A
	// ----------------------------------------------------------------
	int ComputeFinalPeriod() const
	{
		const bool bGlissando = m_GlissandoControl && IsTonePortamento() && m_TonePortaPeriod != m_TonePortaPeriodTarget;
		const int Period = bGlissando ? m_GlissandoPeriod : GetPeriod();

		return FMax(1, Period + GetPeriodAdd() + GetPeriodInstrumentAdd());
	}

	// ----------------------------------------------------------------
	// Function:	ComputeNotePeriod
	// Description: N/A
	// ----------------------------------------------------------------
	int ComputeNotePeriod(int Note, int FineTune) const
	{
		if (m_pSong->HasFormatFlag(FLAG_LINEAR_FREQUENCY_TABLE))
		{
			// Linear Periods
			return 7680 - (Note << 6) - (FineTune >> 1);
		}
		else
		{
			// Amiga Periods
			const int RelNote	= Note % 12;
			const int Octave	= Note / 12;

			// Table Indices
			const int Index0	= (RelNote << 3) + (FineTune >> 4) + 8;
			const int Index1	= Index0 + 1;

			// Period Values
			const int Period0	= FModuleUtil::ms_aXMAmigaPeriodTable[Index0];
			const int Period1	= FModuleUtil::ms_aXMAmigaPeriodTable[Index1];

			// Interpolate for finer tuning
			const int Period	= Period0 + ((Period1 - Period0) * (FineTune & 0xF) >> 4);

			return Period >> Octave;
		}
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
		// Volume and panning
		SetVolumeAdd(0);

		if (m_pSample)
		{
			SetVolume(m_pSample->m_Volume);

			if (m_pSong->HasFormatFlag(FLAG_NO_PANNING_RESET) == false)
				SetPanning(m_pSample->m_Panning);
		}

		// Retrig vibrato wave form
		if (!(m_VibratoControl & 4))
			m_VibratoPosition = 32;

		// Retrig tremolo wave form
		if (!(m_TremoloControl & 4))
			m_TremoloPosition = 32;

		// Effects
		m_TremorTick = 0;
		m_MultiRetrigTick = 0;

		// Instrument
		m_InstVolEnvelopePosition = 0;
		m_InstPanEnvelopePosition = 0;
		m_InstVibPosition = 0;
		m_InstVibSweepPosition = 0;
		m_FadeOutVolume = 0x8000;
		m_EnvelopeVolume = 64;
		m_EnvelopePanning = 32;
		m_bKeyOff = false;

		FlagMixerChange(F_MOD_MIXERCHANGE_VOLUME | F_MOD_MIXERCHANGE_PANNING);
	}

	// ----------------------------------------------------------------
	// Function:	ResetInstrumentOnKeyOff
	// Description: N/A
	// ----------------------------------------------------------------
	void ResetInstrumentOnKeyOff()
	{
		// Volume and Pan
		SetVolumeAdd(0);

		if (m_pSample)
		{
			SetVolume(m_pSample->m_Volume);

			if (m_pSong->HasFormatFlag(FLAG_NO_PANNING_RESET) == false)
				SetPanning(m_pSample->m_Panning);
		}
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
	// Function:	InitVolumeSlide
	// Description: N/A
	// ----------------------------------------------------------------
	void InitVolumeSlide(FModuleFlowState* pFlow, int Speed, bool bRememberLast)
	{
		if (pFlow->GetSpeed() == 1)
			return;

		if (bRememberLast)
		{
			if (Speed)
				m_VolumeSlideSpeed = Speed;
		}
		else
			m_VolumeSlideSpeed = Speed;
	}

	// ----------------------------------------------------------------
	// Function:	UpdateVolumeSlide
	// Description: N/A
	// ----------------------------------------------------------------
	void UpdateVolumeSlide()
	{
		SetVolume(GetVolume() + m_VolumeSlideSpeed);
	}

	// ----------------------------------------------------------------
	// Function:	InitGlobalVolumeSlide
	// Description: N/A
	// ----------------------------------------------------------------
	void InitGlobalVolumeSlide(int Speed)
	{
		if (Speed)
			m_GlobalVolumeSlideSpeed = Speed;
	}

	// ----------------------------------------------------------------
	// Function:	UpdateGlobalVolumeSlide
	// Description: N/A
	// ----------------------------------------------------------------
	void UpdateGlobalVolumeSlide(FModuleFlowState* pFlow)
	{
		pFlow->SetGlobalVolume(pFlow->GetGlobalVolume() + m_GlobalVolumeSlideSpeed);
	}

	// ----------------------------------------------------------------
	// Function:	InitPanSlide
	// Description: N/A
	// ----------------------------------------------------------------
	void InitPanSlide(FModuleFlowState* pFlow, int Speed)
	{
		if (pFlow->GetSpeed() == 1)
			return;

		if (Speed)
			m_PanSlideSpeed = Speed;
	}

	// ----------------------------------------------------------------
	// Function:	UpdatePanSlide
	// Description: N/A
	// ----------------------------------------------------------------
	void UpdatePanSlide()
	{
		SetPanning(GetPanning() + m_PanSlideSpeed);
	}

	// ----------------------------------------------------------------
	// Function:	InitPortaUp
	// Description: N/A
	// ----------------------------------------------------------------
	void InitPortaUp(FModuleFlowState* pFlow, int Speed)
	{
		if (pFlow->GetSpeed() == 1)
			return;

		if (Speed)
			m_PortaUpSpeed = Speed * 4;
	}

	// ----------------------------------------------------------------
	// Function:	UpdatePortaUp
	// Description: N/A
	// ----------------------------------------------------------------
	void UpdatePortaUp()
	{
		LowerPeriod(m_PortaUpSpeed);
	}

	// ----------------------------------------------------------------
	// Function:	InitPortaDown
	// Description: N/A
	// ----------------------------------------------------------------
	void InitPortaDown(FModuleFlowState* pFlow, int Speed)
	{
		if (pFlow->GetSpeed() == 1)
			return;

		if (Speed)
			m_PortaDownSpeed = Speed << 2;
	}

	// ----------------------------------------------------------------
	// Function:	UpdatePortaDown
	// Description: N/A
	// ----------------------------------------------------------------
	void UpdatePortaDown()
	{
		// FIXME: this doesn't sound exactly like FT2 when sliding over variable type limits
		RaisePeriod(m_PortaDownSpeed);
	}

	// ----------------------------------------------------------------
	// Function:	InitTonePorta
	// Description: N/A
	// ----------------------------------------------------------------
	void InitTonePorta(int Period, int Speed)
	{
		if (Period)
		{
			if (Period != GetPeriod())
			{
				m_TonePortaPeriod = GetPeriod() != 0 ? GetPeriod() : Period;
				m_TonePortaPeriodTarget = Period;
			}
			else
			{
				m_TonePortaPeriod = 0;
				m_TonePortaPeriodTarget = 0;
			}
		}
		else if (m_TonePortaPeriod != GetPeriod())
		{
			if (m_TonePortaPeriod == m_TonePortaPeriodTarget)
				m_TonePortaPeriod = FMin(m_TonePortaPeriodTarget, GetPeriod());
			else
				m_TonePortaPeriod = FMax(m_TonePortaPeriodTarget, GetPeriod());
		}

		if (Speed)
			m_TonePortaSpeed = Speed << 2;

		UpdateGlissando();
	}

	// ----------------------------------------------------------------
	// Function:	UpdateTonePorta
	// Description: N/A
	// ----------------------------------------------------------------
	void UpdateTonePorta()
	{
		if (m_TonePortaPeriodTarget > 0)
		{
			if (m_TonePortaPeriod < m_TonePortaPeriodTarget)
			{
				m_TonePortaPeriod += m_TonePortaSpeed;

				if (m_TonePortaPeriod > m_TonePortaPeriodTarget)
					m_TonePortaPeriod = m_TonePortaPeriodTarget;
			}
			else if (m_TonePortaPeriod > m_TonePortaPeriodTarget)
			{
				m_TonePortaPeriod -= m_TonePortaSpeed;

				if (m_TonePortaPeriod < m_TonePortaPeriodTarget)
					m_TonePortaPeriod = m_TonePortaPeriodTarget;
			}

			SetPeriod(m_TonePortaPeriod);	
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
				const int NotePeriodHigh = ComputeNotePeriod(m_GlissandoCachedNote, m_LastFineTune);
				const int NotePeriodLow = ComputeNotePeriod(m_GlissandoCachedNote + 1, m_LastFineTune);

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
	// Function:	DoFinePortaUp
	// Description: N/A
	// ----------------------------------------------------------------
	void DoFinePortaUp(int Speed)
	{
		if (Speed)
			m_FinePortaUpSpeed = Speed << 2;

		LowerPeriod(m_FinePortaUpSpeed);
	}

	// ----------------------------------------------------------------
	// Function:	DoFinePortaDown
	// Description: N/A
	// ----------------------------------------------------------------
	void DoFinePortaDown(int Speed)
	{
		if (Speed)
			m_FinePortaDownSpeed = Speed << 2;

		RaisePeriod(m_FinePortaDownSpeed);
	}

	// ----------------------------------------------------------------
	// Function:	DoExtraFinePortaUp
	// Description: N/A
	// ----------------------------------------------------------------
	void DoExtraFinePortaUp(int Speed)
	{
		if (Speed)
			m_ExtraFinePortaUpSpeed = Speed;

		LowerPeriod(m_ExtraFinePortaUpSpeed);
	}

	// ----------------------------------------------------------------
	// Function:	DoExtraFinePortaDown
	// Description: N/A
	// ----------------------------------------------------------------
	void DoExtraFinePortaDown(int Speed)
	{
		if (Speed)
			m_ExtraFinePortaDownSpeed = Speed;

		RaisePeriod(m_ExtraFinePortaDownSpeed);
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
	// Function:	DoFineVolumeSlide
	// Description: N/A
	// ----------------------------------------------------------------
	void DoFineVolumeSlide(int Speed)
	{
		if (Speed)
			m_FineVolumeSlideSpeed = Speed;

		SetVolume( GetVolume() + m_FineVolumeSlideSpeed );
	}

	// ----------------------------------------------------------------
	// Function:	DoArpeggio
	// Description: N/A
	// ----------------------------------------------------------------
	void DoArpeggio(int Tick)
	{
		if (!m_pSample)
			return;

		const int Note0 = m_Note.GetEffectParam0();
		const int Note1 = m_Note.GetEffectParam1();

		if (m_pSong->HasFormatFlag(FLAG_LINEAR_FREQUENCY_TABLE))
		{
			switch (Tick % 3)
			{
				case 0:
					SetPeriodAdd(0);
					break;
				case 1:
					SetPeriodAdd(-(Note0 << 6));
					break;
				case 2:
					SetPeriodAdd(-(Note1 << 6));
					break;
			}
		}
		else
		{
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
	}

	// ----------------------------------------------------------------
	// Function:	InitVibrato
	// Description: N/A
	// ----------------------------------------------------------------
	void InitVibrato(FModuleFlowState* pFlow, int Speed, int Depth)
	{
		if (pFlow->GetSpeed() == 1)
			return;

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
				SetPeriodAdd(m_VibratoDepth * -FModuleUtil::ms_aSinVibratoTable[m_VibratoPosition] >> 5);
				break;

			case 1: // Ramp down
				SetPeriodAdd(m_VibratoDepth * (m_VibratoPosition - 32) >> 2);
				break;

			case 2: // Square
			case 3:
				SetPeriodAdd(m_VibratoDepth * (m_VibratoPosition < 32 ? -8 : 8));
				break;
		}

		m_VibratoPosition = (m_VibratoPosition + m_VibratoSpeed) & 63;
	}

	// ----------------------------------------------------------------
	// Function:	InitTremolo
	// Description: N/A
	// ----------------------------------------------------------------
	void InitTremolo(FModuleFlowState* pFlow, int Speed, int Depth)
	{
		if (pFlow->GetSpeed() == 1)
			return;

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
		if (!m_pSample || m_Note.m_NoteNumber == -1)
			return;

		if (SampleOffset)
			m_SampleOffset = SampleOffset;

		// Stop if >= Loop End
		if (m_pSample->m_LoopMode != FWaveform::LOOP_NONE)
		{
			if (m_SampleOffset >= m_pSample->m_LoopEnd)
			{
				StopVoice();
				return;
			}
		}

		// Stop if >= Data Length
		if (m_SampleOffset >= m_pSample->m_nSamples)
		{
			StopVoice();
			return;
		}

		SetTrigPosition(m_SampleOffset);
	}

	// ----------------------------------------------------------------
	// Function:	InitMultiRetrig
	// Description: N/A
	// ----------------------------------------------------------------
	void InitMultiRetrig(int Vol, int Rate)
	{
		if (Vol)
			m_MultiRetrigVol = Vol;

		if (Rate)
			m_MultiRetrigRate = Rate;

		UpdateMultiRetrig();
	}

	// ----------------------------------------------------------------
	// Function:	UpdateMultiRetrig
	// Description: N/A
	// ----------------------------------------------------------------
	void UpdateMultiRetrig()
	{
		if (++m_MultiRetrigTick >= m_MultiRetrigRate)
		{
			m_MultiRetrigTick = 0;

			SetPeriod(m_TrigPeriod);
			RetrigVoice();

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
	// Function:	InitTremor
	// Description: N/A
	// ----------------------------------------------------------------
	void InitTremor(int OnTime, int OffTime)
	{
		if (OnTime || OffTime)
		{
			m_TremorOn = OnTime + 1;
			m_TremorOff = OffTime + 1;
		}
	}

	// ----------------------------------------------------------------
	// Function:	UpdateTremor
	// Description: N/A
	// ----------------------------------------------------------------
	void UpdateTremor()
	{
		if (m_TremorTick == 0)
			SetMuted(false);
		else if (m_TremorTick == m_TremorOn)
			SetMuted(true);

		if (++m_TremorTick >= m_TremorOn + m_TremorOff)
			m_TremorTick = 0;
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

			--m_PatternRepeatCount;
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
		const int v = m_Note.m_VolumeColumn;

		return c == EFFECT_TONE_PORTA || c == EFFECT_VOLSLIDE_TONE_PORTA || (v>>4) == VOLCOL_TONE_PORTA;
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
	// Function:	IsKeyOff
	// Description: N/A
	// ----------------------------------------------------------------
	bool IsKeyOff() const
	{
		return m_Note.m_NoteNumber == F_MOD_NOTE_KEY_OFF || m_Note.m_Effect == EFFECT_KEY_OFF;
	}

	// ----------------------------------------------------------------
	// Function:	GetAbsoluteNoteNumber
	// Description: N/A
	// ----------------------------------------------------------------
	int GetAbsoluteNoteNumber(int NoteNumber) const
	{
		return FClamp(NoteNumber + m_pSample->m_RelativeNote, 0, 118);
	}

private:
	uint32 m_SampleOffset;
	int16 m_TrigPeriod; // Remember the unaltered period (no portamento, etc). Used for retrig
	int16 m_PatternRepeatStart;
	int16 m_PatternRepeatCount;
	int16 m_PortaUpSpeed;
	int16 m_PortaDownSpeed;
	int16 m_TonePortaSpeed;
	int16 m_TonePortaPeriod;
	int16 m_TonePortaPeriodTarget;
	int16 m_GlissandoPeriod;
	uint8 m_FinePortaUpSpeed;
	uint8 m_FinePortaDownSpeed;
	uint8 m_ExtraFinePortaUpSpeed;
	uint8 m_ExtraFinePortaDownSpeed;
	uint8 m_GlissandoControl;
	uint8 m_GlissandoCachedNote;
	uint8 m_VibratoPosition;
	uint8 m_VibratoControl;
	uint8 m_VibratoSpeed;
	uint8 m_VibratoDepth;
	uint8 m_TremoloPosition;
	uint8 m_TremoloControl;
	uint8 m_TremoloSpeed;
	uint8 m_TremoloDepth;
	uint8 m_MultiRetrigTick;
	uint8 m_MultiRetrigRate;
	uint8 m_MultiRetrigVol;
	uint8 m_TremorTick;
	uint8 m_TremorOn;
	uint8 m_TremorOff;
	int8 m_VolumeSlideSpeed;
	int8 m_FineVolumeSlideSpeed;
	int8 m_GlobalVolumeSlideSpeed;
	int8 m_PanSlideSpeed;
	int8 m_LastFineTune;

	// Instrument Envelope & Vibrato
	bool m_bKeyOff;
	uint8 m_EnvelopeVolume;				// 0 - 64
	uint8 m_EnvelopePanning;			// 0 - 64
	uint16 m_InstVolEnvelopePosition;	// Table Position
	uint16 m_InstPanEnvelopePosition;	// Table Position
	uint16 m_InstVibPosition;
	uint16 m_InstVibSweepPosition;
	uint16 m_FadeOutVolume;				// 0x0 - 0x8000
};
