// ----------------------------------------------------------------
// File: mod_channel_ft2.h
//
// Todo: Emulate FT2 E60 bug
//       Glissando
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#pragma once

#if defined MODULE_XM || defined MODULE_MOD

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
		FLAG_PERIOD_SCALE_AMIGA				= 0x1,	// Non-linear (Amiga) period scale
		FLAG_PERIOD_SCALE_LINEAR			= 0x2,	// Linear period scale
		FLAG_NO_PAN_POSITION_RESET			= 0x4,	// Used when playing .MOD with Fast Tracker II emulation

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
		EFFECT_SET_PANNING_POSITION			= 0x8,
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
	// Function:	OnInitialize
	// Description: N/A
	// ----------------------------------------------------------------
	virtual void OnInitialize() override
	{
		m_PortaUpSpeed = 0;
		m_PortaDownSpeed = 0;
		m_FinePortaUpSpeed = 0;
		m_FinePortaDownSpeed = 0;
		m_ExtraFinePortaUpSpeed = 0;
		m_ExtraFinePortaDownSpeed = 0;
		m_TonePortaPeriod = 0;
		m_TonePortaSpeed = 0;

		m_VolumeSlideSpeed = 0;
		m_GlobalVolumeSlideSpeed = 0;
		m_PanSlideSpeed = 0;
		m_FineVolumeSlideSpeed = 0;
		m_VibratoPosition = 32;
		m_VibratoSpeed = 0;
		m_VibratoDepth = 0;
		m_TremoloPosition = 32;
		m_TremoloSpeed = 0;
		m_TremoloDepth = 0;
		m_WaveControl = 0;
		m_SampleOffset = 0;
		m_MultiRetrigTick = 0;
		m_MultiRetrigRate = 1;
		m_MultiRetrigVol = 0;
		m_TremorTick = 0;
		m_TremorOn = 1;
		m_TremorOff = 1;
		m_PatternRepeatStart = 0;
		m_PatternRepeatCount = -1;

		m_TrigPeriod = -1;

		ResetInstrument();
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
		return m_Note.m_Note == MOD_NOTE_KEYOFF || m_Note.m_Effect == EFFECT_KEY_OFF;
	}

	// ----------------------------------------------------------------
	// Function:	GetFineTune
	// Description: N/A
	// ----------------------------------------------------------------
	int32 GetFineTune() const
	{
		if (m_Note.m_Effect == EFFECT_E_COMMANDS && m_Note.GetEffectParam0() == EFFECT_E_SET_FINETUNE)
			return m_Note.GetEffectParam1() * 256/16 - 128;
		else
			return m_pSample->m_FineTune;
	}

	// ----------------------------------------------------------------
	// Function:	ComputePeriod
	// Description: N/A
	// ----------------------------------------------------------------
	virtual int ComputePeriod(int Note, int FineTune) const override
	{
		if (m_pSong->HasFormatFlag(FLAG_PERIOD_SCALE_AMIGA))
		{
			// Amiga Periods
			const int RelNote	= Note % 12;
			const int Octave	= Note / 12;

			// Table Indices
			const int Index0	= (RelNote << 3) + (FineTune >> 4) + 8;
			const int Index1	= Index0 + 1;

			// Period Values
			const int Period0	= FModuleUtil::ms_XMAmigaPeriodTable[Index0] << 4;
			const int Period1	= FModuleUtil::ms_XMAmigaPeriodTable[Index1] << 4;

			// Interpolate for finer tuning
			const int Period = Period0 + ((Period1 - Period0) * (FineTune & 0xF) >> 4);

			return Period >> Octave;
		}
		else
		{
			// Linear Periods
			return 7680 - (Note << 6) - (FineTune >> 1);
		}
	}

	// ----------------------------------------------------------------
	// Function:	ComputeFrequency
	// Description: N/A
	// ----------------------------------------------------------------
	virtual int ComputeFrequency(int Period) const override
	{
		// Period = ((Period + 32)&~63);         Glissando test

		if (m_pSong->HasFormatFlag(FLAG_PERIOD_SCALE_AMIGA))
			return 8363*1712 / Period;
		else
			return FModuleUtil::ms_XMLinearFreqTable[Period % 768] >> (Period / 768);
	}

	// ----------------------------------------------------------------
	// Function:	ComputeChannelVolume
	// Description: N/A
	// ----------------------------------------------------------------
	virtual int ComputeChannelVolume() const override
	{
		int32 ChannelVolume;

		if (m_VolumeAdd)
			ChannelVolume = FClamp(int(m_Volume) + int(m_VolumeAdd), 0, 64);
		else
			ChannelVolume = m_Volume;

		return m_FadeOutVolume * m_EnvelopeVolume * ChannelVolume >> 21;
	}

	// ----------------------------------------------------------------
	// Function:	ComputeChannelPan
	// Description: N/A
	// ----------------------------------------------------------------
	virtual int ComputeChannelPan() const override
	{
		return m_Pan + ((m_EnvelopePanning - 32) * (128 - FMath::Abs(m_Pan - 128)) >> 5);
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

		if (m_pSample)
		{
			SetVolume(m_pSample->m_Volume);

			if (m_pSong->HasFormatFlag(FLAG_NO_PAN_POSITION_RESET) == false)
				SetPanning(m_pSample->m_Pan);
		}

		// Wave control
		if ((m_WaveControl & 0xF) < 4)
			m_VibratoPosition = 32;

		if ((m_WaveControl >> 4) < 4)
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

		m_MixerChanges |= MOD_MIXERCHANGE_VOLUME | MOD_MIXERCHANGE_PANNING;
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

			if (m_pSong->HasFormatFlag(FLAG_NO_PAN_POSITION_RESET) == false)
				SetPanning(m_pSample->m_Pan);
		}
	}

	// ----------------------------------------------------------------
	// Function:	HandleNewNote
	// Description: N/A
	// ----------------------------------------------------------------
	int16 HandleNewNote()
	{
		m_NoteNumber = m_Note.m_Note;

		// Period & Sample
		const bool bTonePorta = IsTonePortamento();
		int16 Period = 0;

		if (!bTonePorta)
		{
			// What sample is used to play this note on this instrument
			if (!IsValidNote(m_iInstrument, m_NoteNumber))
			{
				StopVoice();
				return 0;
			}

			m_pInstrument = &m_pSong->GetInstrumentRef(m_iInstrument);
			m_iSample = m_pInstrument->GetSampleIndexForNote(m_NoteNumber);
			m_pSample = m_pInstrument->GetSamplePtr(m_iSample);

			m_InstVolEnvelopePosition = FMin((int)m_InstVolEnvelopePosition, m_pInstrument->m_VolEnvelopeTableSize - 1);
			m_InstPanEnvelopePosition = FMin((int)m_InstPanEnvelopePosition, m_pInstrument->m_PanEnvelopeTableSize - 1);
		}

		if (m_pSample)
		{
			// Note to play
			const int SampleNote = FClamp(m_NoteNumber + m_pSample->m_RelativeNote, 0, 118);

			// Calculate period value from note number and finetune
			Period = ComputePeriod(SampleNote, GetFineTune());

			if (!IsValidNote(m_iInstrument, m_NoteNumber))
				return Period;

			if (!bTonePorta)
			{
				SetPeriod(Period);
				SetPeriodAdd(0);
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
	virtual void OnProcessRow(FMODFlow* pFlow, const FModuleNote& Note) override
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
			m_iInstrument = m_Note.m_iInstrument;

		// Note number
		if (m_Note.m_Note != -1 && m_Note.m_Note != MOD_NOTE_KEYOFF && m_iInstrument != -1)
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
	// Function:	InitEffects
	// Description: Only on tick 0
	// ----------------------------------------------------------------
	void InitEffects(FMODFlow* pFlow, int Period)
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
					SetPanning(VolumeColumnParam * 255 / 0xF);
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

				case EFFECT_SET_PANNING_POSITION:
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

						case EFFECT_E_SET_VIBRATO_CTRL:
							m_WaveControl &= 0xF0;
							m_WaveControl |= EffectParam1;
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
							m_WaveControl &= 0x0F;
							m_WaveControl |= EffectParam1 << 4;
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
						pFlow->SetBPM(EffectParam);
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
						m_InstVolEnvelopePosition = FMin((int)EffectParam, m_pInstrument->m_VolEnvelopeTableSize - 1);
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
	// Function:	OnProcessEffects
	// Description: Only on tick > 0
	// ----------------------------------------------------------------
	virtual void OnProcessEffects(FMODFlow* pFlow) override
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
					DoVolumeSlide();
					break;

				case VOLCOL_VIBRATO:
					DoVibrato();
					break;

				case VOLCOL_PANNING_SLIDE_LEFT:
				case VOLCOL_PANNING_SLIDE_RIGHT:
					DoPanSlide();
					break;

				case VOLCOL_TONE_PORTA:
					DoTonePorta();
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
					DoPortaUp();
					break;

				case EFFECT_PORTA_DOWN:
					DoPortaDown();
					break;

				case EFFECT_TONE_PORTA:
					DoTonePorta();
					break;

				case EFFECT_VIBRATO:
					DoVibrato();
					break;

				case EFFECT_VOLSLIDE_TONE_PORTA:
					DoVolumeSlide();
					DoTonePorta();
					break;

				case EFFECT_VOLSLIDE_VIBRATO:
					DoVolumeSlide();
					DoVibrato();
					break;

				case EFFECT_TREMOLO:
					DoTremolo();
					break;

				case EFFECT_VOLUME_SLIDE:
					DoVolumeSlide();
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
					DoGlobalVolumeSlide(pFlow);
					break;

				case EFFECT_PANNING_SLIDE:
					DoPanSlide();
					break;

				case EFFECT_MULTI_RETRIG:
					DoMultiRetrig();
					break;

				case EFFECT_TREMOR:
					DoTremor();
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
		if (m_pInstrument->m_VibRate && m_pInstrument->m_VibDepth)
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

			m_MixerChanges |= MOD_MIXERCHANGE_VOLUME;
		}

		// Volume Envelope
		if (m_pInstrument->m_VolEnvelopeFlags & MOD_ENVELOPE_ON)
			ProcessVolumeEnvelope();

		// Panning Envelope
		if (m_pInstrument->m_PanEnvelopeFlags & MOD_ENVELOPE_ON)
			ProcessPanningEnvelope();
	}

	// ----------------------------------------------------------------
	// Function:	ProcessInstrumentVibrato
	// Description: N/A
	// ----------------------------------------------------------------
	void ProcessInstrumentVibrato()
	{
		const int VibDepth = m_pInstrument->m_VibDepth;
		const int VibSweep = m_pInstrument->m_VibSweep;
		const int VibRate  = m_pInstrument->m_VibRate;

		int Depth = 0;

		switch (m_pInstrument->m_VibType)
		{
				// Sine
			case 0:
				Depth = FModuleUtil::ms_XMInstSinVibratoTable[m_InstVibPosition];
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
		const int Flags			= m_pInstrument->m_VolEnvelopeFlags;
		const int LoopStart		= m_pInstrument->m_VolLoopStart;
		const int LoopEnd		= m_pInstrument->m_VolLoopEnd;
		const int SustainPoint	= m_pInstrument->m_VolSustainPoint;
		const int TableSize		= m_pInstrument->m_VolEnvelopeTableSize;

		uint16& rPosition		= m_InstVolEnvelopePosition;
		const uint8* pTable		= m_pInstrument->m_pVolEnvelopeTable;

		// Loop End
		if ((Flags & MOD_ENVELOPE_LOOP) && rPosition == LoopEnd)
			rPosition = LoopStart;

		// Update volume
		const uint8 EnvelopeVolume = pTable[rPosition];
		if (m_EnvelopeVolume != EnvelopeVolume)
		{
			m_EnvelopeVolume = EnvelopeVolume;
			m_MixerChanges |= MOD_MIXERCHANGE_VOLUME;
		}

		// Sustain
		if ((Flags & MOD_ENVELOPE_SUSTAIN) && !m_bKeyOff)
		{
			if (rPosition != SustainPoint)
				rPosition++;
		}
		else
			rPosition++;

		if (rPosition >= TableSize)
			rPosition = TableSize - 1;

		// Loop End
		if ((Flags & MOD_ENVELOPE_LOOP) && rPosition == LoopEnd)
			rPosition = LoopStart;
	}

	// ----------------------------------------------------------------
	// Function:	ProcessPanningEnvelope
	// Description: N/A
	// ----------------------------------------------------------------
	void ProcessPanningEnvelope()
	{
		const int Flags			= m_pInstrument->m_PanEnvelopeFlags;
		const int LoopStart		= m_pInstrument->m_PanLoopStart;
		const int LoopEnd		= m_pInstrument->m_PanLoopEnd;
		const int SustainPoint	= m_pInstrument->m_PanSustainPoint;
		const int TableSize		= m_pInstrument->m_PanEnvelopeTableSize;

		uint16& rPosition		= m_InstPanEnvelopePosition;
		const uint8* pTable		= m_pInstrument->m_pPanEnvelopeTable;

		// Update panning
		const uint8 EnvelopePanning = pTable[rPosition];
		if (m_EnvelopePanning != EnvelopePanning)
		{
			m_EnvelopePanning = EnvelopePanning;
			m_MixerChanges |= MOD_MIXERCHANGE_PANNING;
		}

		// Sustain
		if ((Flags & MOD_ENVELOPE_SUSTAIN) && !m_bKeyOff)
		{
			if (rPosition != SustainPoint)
				rPosition++;
		}
		else
			rPosition++;

		if (rPosition >= TableSize)
			rPosition = TableSize - 1;

		// Loop End
		if ((Flags & MOD_ENVELOPE_LOOP) && rPosition >= LoopEnd)
			rPosition = LoopStart;
	}

	// ----------------------------------------------------------------
	// Function:	AddPeriod
	// Description: N/A
	// ----------------------------------------------------------------
	void AddPeriod(int Add)
	{
		SetPeriod(FMax(1, GetPeriod() + Add));
	}

	// ----------------------------------------------------------------
	// Function:	InitVolumeSlide
	// Description: N/A
	// ----------------------------------------------------------------
	void InitVolumeSlide(FMODFlow* pFlow, int Speed, bool bRememberLast)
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
	// Function:	DoVolumeSlide
	// Description: N/A
	// ----------------------------------------------------------------
	void DoVolumeSlide()
	{
		SetVolume( m_Volume + m_VolumeSlideSpeed );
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
	// Function:	DoGlobalVolumeSlide
	// Description: N/A
	// ----------------------------------------------------------------
	void DoGlobalVolumeSlide(FMODFlow* pFlow)
	{
		pFlow->SetGlobalVolume(pFlow->GetGlobalVolume() + m_GlobalVolumeSlideSpeed);
	}

	// ----------------------------------------------------------------
	// Function:	InitPanSlide
	// Description: N/A
	// ----------------------------------------------------------------
	void InitPanSlide(FMODFlow* pFlow, int Speed)
	{
		if (pFlow->GetSpeed() == 1)
			return;

		if (Speed)
			m_PanSlideSpeed = Speed;
	}

	// ----------------------------------------------------------------
	// Function:	DoPanSlide
	// Description: N/A
	// ----------------------------------------------------------------
	void DoPanSlide()
	{
		SetPanning(m_Pan + m_PanSlideSpeed);
	}

	// ----------------------------------------------------------------
	// Function:	InitPortaUp
	// Description: N/A
	// ----------------------------------------------------------------
	void InitPortaUp(FMODFlow* pFlow, int Speed)
	{
		if (pFlow->GetSpeed() == 1)
			return;

		if (Speed)
			m_PortaUpSpeed = Speed * 4;
	}

	// ----------------------------------------------------------------
	// Function:	DoPortaUp
	// Description: N/A
	// ----------------------------------------------------------------
	void DoPortaUp()
	{
		AddPeriod(-m_PortaUpSpeed);
	}

	// ----------------------------------------------------------------
	// Function:	InitPortaDown
	// Description: N/A
	// ----------------------------------------------------------------
	void InitPortaDown(FMODFlow* pFlow, int Speed)
	{
		if (pFlow->GetSpeed() == 1)
			return;

		if (Speed)
			m_PortaDownSpeed = Speed << 2;
	}

	// ----------------------------------------------------------------
	// Function:	DoPortaDown
	// Description: N/A
	// ----------------------------------------------------------------
	void DoPortaDown()
	{
		// FIXME: this doesn't sound exactly like FT2 when sliding over variable type limits
		m_Period += m_PortaDownSpeed;
		m_MixerChanges |= MOD_MIXERCHANGE_PERIOD;
	}

	// ----------------------------------------------------------------
	// Function:	InitTonePorta
	// Description: N/A
	// ----------------------------------------------------------------
	void InitTonePorta(int Period, int Speed)
	{
		if (Period)
			m_TonePortaPeriod = Period;

		if (Speed)
			m_TonePortaSpeed = Speed << 2;
	}

	// ----------------------------------------------------------------
	// Function:	DoFinePortaUp
	// Description: N/A
	// ----------------------------------------------------------------
	void DoFinePortaUp(int Speed)
	{
		if (Speed)
			m_FinePortaUpSpeed = Speed << 2;

		SetPeriod( FMax(1, m_Period - m_FinePortaUpSpeed) );
	}

	// ----------------------------------------------------------------
	// Function:	DoFinePortaDown
	// Description: N/A
	// ----------------------------------------------------------------
	void DoFinePortaDown(int Speed)
	{
		if (Speed)
			m_FinePortaDownSpeed = Speed << 2;

		SetPeriod( FMax(1, m_Period + m_FinePortaDownSpeed) );
	}

	// ----------------------------------------------------------------
	// Function:	DoExtraFinePortaUp
	// Description: N/A
	// ----------------------------------------------------------------
	void DoExtraFinePortaUp(int Speed)
	{
		if (Speed)
			m_ExtraFinePortaUpSpeed = Speed;

		SetPeriod( FMax(1, m_Period - m_ExtraFinePortaUpSpeed) );
	}

	// ----------------------------------------------------------------
	// Function:	DoExtraFinePortaDown
	// Description: N/A
	// ----------------------------------------------------------------
	void DoExtraFinePortaDown(int Speed)
	{
		if (Speed)
			m_ExtraFinePortaDownSpeed = Speed;

		SetPeriod( FMax(1, m_Period + m_ExtraFinePortaDownSpeed) );
	}

	// ----------------------------------------------------------------
	// Function:	DoTonePorta
	// Description: N/A
	// ----------------------------------------------------------------
	void DoTonePorta()
	{
		if (m_TonePortaPeriod > 0)
		{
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
			}

			m_MixerChanges |= MOD_MIXERCHANGE_PERIOD;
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
	// Function:	DoFineVolumeSlide
	// Description: N/A
	// ----------------------------------------------------------------
	void DoFineVolumeSlide(int Speed)
	{
		if (Speed)
			m_FineVolumeSlideSpeed = Speed;

		SetVolume( m_Volume + m_FineVolumeSlideSpeed );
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

		if (m_pSong->HasFormatFlag(FLAG_PERIOD_SCALE_LINEAR))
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
					SetPeriodAdd( FModuleUtil::RaiseAmigaPeriod(m_Period, Note0) - m_Period );
					break;

				case 2:
					SetPeriodAdd( FModuleUtil::RaiseAmigaPeriod(m_Period, Note1) - m_Period );
					break;
			}
		}
	}

	// ----------------------------------------------------------------
	// Function:	InitVibrato
	// Description: N/A
	// ----------------------------------------------------------------
	void InitVibrato(FMODFlow* pFlow, int Speed, int Depth)
	{
		if (pFlow->GetSpeed() == 1)
			return;

		if (Speed)
			m_VibratoSpeed = Speed;

		if (Depth)
			m_VibratoDepth = Depth;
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
				SetPeriodAdd(m_VibratoDepth * -FModuleUtil::ms_SinVibratoTable[m_VibratoPosition] >> 5);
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
	void InitTremolo(FMODFlow* pFlow, int Speed, int Depth)
	{
		if (pFlow->GetSpeed() == 1)
			return;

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
				SetVolumeAdd(m_TremoloDepth * -FModuleUtil::ms_SinVibratoTable[m_TremoloPosition] >> 6);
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
		if (!m_pSample || m_Note.m_Note == -1)
			return;

		if (SampleOffset)
			m_SampleOffset = SampleOffset;

		// Stop if >= Loop End
		if (m_pSample->m_PlayMode != MOD_PLAYMODE_NORMAL)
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

		DoMultiRetrig();
	}

	// ----------------------------------------------------------------
	// Function:	DoMultiRetrig
	// Description: N/A
	// ----------------------------------------------------------------
	void DoMultiRetrig()
	{
		if (++m_MultiRetrigTick >= m_MultiRetrigRate)
		{
			m_MultiRetrigTick = 0;

			SetPeriod(m_TrigPeriod);
			RetrigVoice();

			if (m_MultiRetrigVol)
			{
				switch (m_MultiRetrigVol)
				{
					case 1:
						m_Volume--;
						break;
					case 2:
						m_Volume -= 2;
						break;
					case 3:
						m_Volume -= 4;
						break;
					case 4:
						m_Volume -= 8;
						break;
					case 5:
						m_Volume -= 16;
						break;
					case 6:
						m_Volume = m_Volume * 2 / 3;
						break;
					case 7:
						m_Volume >>= 1;
						break;
					case 9:
						m_Volume++;
						break;
					case 0xA:
						m_Volume += 2;
						break;
					case 0xB:
						m_Volume += 4;
						break;
					case 0xC:
						m_Volume += 8;
						break;
					case 0xD:
						m_Volume += 16;
						break;
					case 0xE:
						m_Volume = m_Volume * 3 / 2;
						break;
					case 0xF:
						m_Volume <<= 1;
						break;
				};

				SetVolume(m_Volume);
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
	// Function:	DoTremor
	// Description: N/A
	// ----------------------------------------------------------------
	void DoTremor()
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
	int DoPatternRepeat(FMODFlow* pFlow, int Count)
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

private:
	// Remember the unaltered period (no portamento, etc). Used for retrig
	int16	m_TrigPeriod;

	// Effects
	int16	m_PatternRepeatStart;
	int16	m_PatternRepeatCount;
	int16	m_PortaUpSpeed;
	int16	m_PortaDownSpeed;
	uint8	m_FinePortaUpSpeed;
	uint8	m_FinePortaDownSpeed;
	uint8	m_ExtraFinePortaUpSpeed;
	uint8	m_ExtraFinePortaDownSpeed;
	int16	m_TonePortaPeriod;
	int16	m_TonePortaSpeed;
	int8	m_VolumeSlideSpeed;
	int8	m_FineVolumeSlideSpeed;
	int8	m_PanSlideSpeed;
	int8	m_GlobalVolumeSlideSpeed;
	uint8	m_VibratoSpeed;
	uint8	m_VibratoDepth;
	uint8	m_VibratoPosition;
	uint8	m_TremoloSpeed;
	uint8	m_TremoloDepth;
	uint8	m_TremoloPosition;
	uint8	m_WaveControl;
	uint32	m_SampleOffset;
	uint8	m_MultiRetrigTick;
	uint8	m_MultiRetrigRate;
	uint8	m_MultiRetrigVol;
	uint8	m_TremorTick;
	uint8	m_TremorOn;
	uint8	m_TremorOff;

	// Instrument Envelope & Vibrato
	bool	m_bKeyOff;
	uint8	m_EnvelopeVolume;			// 0 - 64
	uint8	m_EnvelopePanning;			// 0 - 64
	uint16	m_InstVolEnvelopePosition;	// Table Position
	uint16	m_InstPanEnvelopePosition;	// Table Position
	uint16	m_InstVibPosition;
	uint16	m_InstVibSweepPosition;
};

#endif
