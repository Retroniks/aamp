// ----------------------------------------------------------------
// File: mod_virtualchannel_it.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <framework/base/math/math.h>
#include <framework/audio/mod/replayer/mod_util.h>
#include "mod_virtualchannel_it.h"
#include "mod_channel_it.h"
#include "mod_sequencer_it.h"

// ----------------------------------------------------------------
// Function:	ComputeFinalVolume
// Description:	N/A
// ----------------------------------------------------------------
void FModuleVirtualChannel_IT::ComputeFinalVolume(int& rVolumeL, int& rVolumeR) const
{
	if (!GetSong()->HasFlag(FModuleChannel_IT::SONG_FLAG_STEREO) || m_FinalPan == PAN_SURROUND)
	{
		rVolumeL = rVolumeR = m_FinalVolume32768 >> 3;
	}
	else
	{
		rVolumeL = (64 - m_FinalPan) * m_FinalVolume32768 >> 8;
		rVolumeR = m_FinalPan * m_FinalVolume32768 >> 8;
	}
}

// ----------------------------------------------------------------
// Function:	UpdateSample
// Description:	N/A
// ----------------------------------------------------------------
void FModuleVirtualChannel_IT::UpdateSample()
{
	if (!(m_Flags & FLAG_CHAN_ON))
		return;

	if (m_Flags & FLAG_RECALC_VOLUME)
	{
		m_Flags &= ~FLAG_RECALC_VOLUME;
		m_Flags |= FLAG_UPDATE_MIXER_VOLUME;
		m_FinalVolume32768 = uint16(((m_Volume * m_ChannelVolume * m_SampleVolume) >> 4) * m_pSequencer->GetGlobalVolume() >> 7);
		m_FinalVolume128 = uint8(m_FinalVolume32768 >> 8);
	}

	if (m_Flags & FLAG_RECALC_PAN)
	{
		m_Flags &= ~FLAG_RECALC_PAN;
		m_Flags |= FLAG_PAN_CHANGED;

		m_ShowPan = m_Pan;

		if (m_Pan == PAN_SURROUND)
			m_FinalPan = m_Pan;
		else
			m_FinalPan = uint8(((int8(m_Pan) - 32) * int8(GetSong()->GetPanningSeparation() >> 1) >> 6) + 32);
	}

	UpdateAutoVibrato();
}

// ----------------------------------------------------------------
// Function:	UpdateInstrument
// Description:	N/A
// ----------------------------------------------------------------
void FModuleVirtualChannel_IT::UpdateInstrument()
{
	if (!(m_Flags & FLAG_CHAN_ON))
		return;

	if (m_Instrument != 0xFF)
	{
		const FModuleInstrument_IT& Instrument = *m_pInstrument;
		const bool bSustainReleased = (m_Flags & FLAG_NOTE_OFF) != 0;

		if (m_Flags & FLAG_PITCHENV_ON)
		{
			if (UpdateEnvelope(Instrument.m_PitchEnvelope, m_PitchEnv, bSustainReleased))
				m_Flags &= ~FLAG_PITCHENV_ON;
		}

		// The last value stays on after the envelope has ended
		if (!(Instrument.m_PitchEnvelope.m_Flags & FModuleInstrument::ENVELOPE_FLAG_FILTER))
		{
			const int EnvValue = int16(uint32(m_PitchEnv.m_Value) >> 8) >> 3;
			if (EnvValue != 0)
			{
				// IT2 keeps the flags from before the slide, so a cut by the slide only turns the host channel off
				const uint16 Flags = m_Flags;
				PitchSlideUpLinear(EnvValue);
				m_Flags = uint16(Flags | FLAG_FREQ_CHANGE);
			}
		}
		else
		{
			// The filter envelope sets the cutoff (0 - 255) in the low byte
			int16 EnvValue = int16(int16(uint32(m_PitchEnv.m_Value) >> 8) >> 6);
			EnvValue = int16(EnvValue + 128);
			if (EnvValue & 0xFF00)
				EnvValue--;

			m_MIDIBank = uint16((m_MIDIBank & 0xFF00) | uint8(EnvValue));
			m_Flags |= FLAG_UPDATE_MIXER_VOLUME;
		}

		if (m_Flags & FLAG_PANENV_ON)
		{
			m_Flags |= FLAG_RECALC_PAN;
			if (UpdateEnvelope(Instrument.m_PanningEnvelope, m_PanEnv, bSustainReleased))
				m_Flags &= ~FLAG_PANENV_ON;
		}

		bool bNoteFade = false;
		bool bTurnOff = false;

		if (m_Flags & FLAG_VOLUME_ENV_ON)
		{
			m_Flags |= FLAG_RECALC_VOLUME;

			if (UpdateEnvelope(Instrument.m_VolumeEnvelope, m_VolumeEnv, bSustainReleased))
			{
				// The end of the envelope stops a note at volume 0 and fades it out otherwise
				m_Flags &= ~FLAG_VOLUME_ENV_ON;

				if ((m_VolumeEnv.m_Value & 0x00FF0000) == 0)
				{
					bTurnOff = true;
				}
				else
				{
					m_Flags |= FLAG_FADEOUT;
					bNoteFade = true;
				}
			}
			else if (!(m_Flags & FLAG_FADEOUT))
			{
				// A released note with a normal envelope loop fades out
				if (bSustainReleased && (Instrument.m_VolumeEnvelope.m_Flags & FModuleInstrument::ENVELOPE_FLAG_LOOP))
				{
					m_Flags |= FLAG_FADEOUT;
					bNoteFade = true;
				}
			}
			else
			{
				bNoteFade = true;
			}
		}
		else if (m_Flags & FLAG_FADEOUT)
		{
			bNoteFade = true;
		}
		else if (m_Flags & FLAG_NOTE_OFF)
		{
			m_Flags |= FLAG_FADEOUT;
			bNoteFade = true;
		}

		if (bNoteFade)
		{
			// IT2 keeps a fadeout of 0x8000 and more for a tick, which overflows the volume, so the note is cut as the safe choice
			m_FadeOut = uint16(m_FadeOut - Instrument.m_FadeOut);
			if (int16(m_FadeOut) <= 0)
			{
				m_FadeOut = 0;
				bTurnOff = true;
			}

			m_Flags |= FLAG_RECALC_VOLUME;
		}

		if (bTurnOff)
		{
			if (!(m_HostChannelNum & HOST_DISOWNED))
			{
				m_HostChannelNum |= HOST_DISOWNED;
				m_pHost->m_Flags &= ~FModuleChannel_IT::FLAG_CHANNEL_ON;
			}

			m_Flags |= FLAG_RECALC_VOLUME | FLAG_NOTE_STOP;
		}
	}

	if (m_Flags & FLAG_RECALC_VOLUME)
	{
		m_Flags &= ~FLAG_RECALC_VOLUME;
		m_Flags |= FLAG_UPDATE_MIXER_VOLUME;

		uint32 Volume = uint16((m_Volume * m_ChannelVolume * m_FadeOut) >> 7);
		Volume = uint16((Volume * m_SampleVolume) >> 7);
		Volume = uint16((Volume * uint16(uint32(m_VolumeEnv.m_Value) >> 8)) >> 14);
		Volume = uint16((Volume * uint32(m_pSequencer->GetGlobalVolume())) >> 7);

		m_FinalVolume32768 = uint16(Volume);
		m_FinalVolume128 = uint8(Volume >> 8);
	}

	if (m_Flags & FLAG_RECALC_PAN)
	{
		m_Flags &= ~FLAG_RECALC_PAN;
		m_Flags |= FLAG_PAN_CHANGED;

		if (m_Pan == PAN_SURROUND)
		{
			m_ShowPan = m_FinalPan = m_Pan;
		}
		else
		{
			// The pan envelope swings the pan by the distance to the nearest side
			int8 PanValue = int8(32 - m_Pan);
			if (PanValue < 0)
				PanValue = int8(int8(PanValue ^ 255) - 255);

			PanValue = int8(32 - PanValue);

			const int8 PanEnvValue = int8(m_PanEnv.m_Value >> 16);
			PanValue = int8(m_Pan + ((PanValue * PanEnvValue) >> 5));
			m_ShowPan = uint8(PanValue);
			PanValue = int8(PanValue - 32);

			m_FinalPan = uint8(int8(((PanValue * int8(GetSong()->GetPanningSeparation() >> 1)) >> 6) + 32));
		}
	}

	UpdateAutoVibrato();
}

// ----------------------------------------------------------------
// Function:	UpdateMixer
// Description:	N/A
// ----------------------------------------------------------------
void FModuleVirtualChannel_IT::UpdateMixer(int nMixSamples)
{
	// The log reads the slave after Update and before the mix
	if ((m_Flags & FLAG_CHAN_ON) && !(m_Flags & FLAG_NOTE_STOP))
	{
		// The log shows the instrument and the song sample in instrument mode and the sample as the instrument in sample mode
		const bool bInstrumentMode = m_pSequencer->IsInstrumentMode();
		const int iInstrument = bInstrumentMode ? m_Instrument - 1 : m_iSample;
		const int iSample = bInstrumentMode ? m_iSample : 0;

		if (GetSong()->IsValidInstrumentSample(iInstrument, iSample))
		{
			const FModuleInstrument* pInstrument = &GetSong()->GetInstrument(iInstrument);

			if ((m_Flags & FLAG_NEW_NOTE) || m_SamplingPosition != m_MixedPosition)
			{
				SetActiveInstrumentSample(iInstrument, iSample);
				SetTrigPosition(m_SamplingPosition);
				RetrigVoice();
			}
			else if (GetActiveInstrument() != pInstrument || GetActiveSample() != &pInstrument->GetSample(iSample))
			{
				// A tone portamento to another instrument keeps playing the sample
				SwapActiveInstrumentSample(iInstrument, iSample);
			}
		}

		SetPeriod(int(FMin<uint32>(m_Frequency, INT32_MAX)));
		SetMuted((m_Flags & FLAG_CHANNEL_MUTED) != 0);

		int VolumeL;
		int VolumeR;
		ComputeFinalVolume(VolumeL, VolumeR);
		if (VolumeL != m_LastVolumeL || VolumeR != m_LastVolumeR)
		{
			m_LastVolumeL = VolumeL;
			m_LastVolumeR = VolumeR;
			FlagMixerChange(F_MOD_MIXERCHANGE_VOLUME);
		}
	}
	else
		StopVoice();

	// Step the mix position like IT2's mixer
	if (m_Flags & FLAG_CHAN_ON)
	{
		if (m_Flags & FLAG_NOTE_STOP)
		{
			m_Flags &= ~FLAG_CHAN_ON;
			m_FinalVolume32768 = 0;
			m_Flags |= FLAG_UPDATE_MIXER_VOLUME;
		}

		if (m_Flags & FLAG_FREQ_CHANGE)
		{
			// The slave stays off with NOTE_STOP set and the log drops it on the same tick. IT2 only cuts at the mix rate, the cut at INT32_MAX / 2 keeps the mix step safe
			if (m_Frequency >> 16 >= uint32(FModuleSequencer_IT::MIX_FREQUENCY) || m_Frequency >= uint32(INT32_MAX / 2))
			{
				EndSample();
				StopVoice();
				m_MixedPosition = m_SamplingPosition;
				return;
			}

			const uint32 Quotient = m_Frequency / FModuleSequencer_IT::MIX_FREQUENCY;
			const uint32 Remainder = m_Frequency % FModuleSequencer_IT::MIX_FREQUENCY;
			m_Delta32 = (Quotient << 16) | uint16((Remainder << 16) / FModuleSequencer_IT::MIX_FREQUENCY);
		}

		// A new note starts with the filter off
		if (m_Flags & FLAG_NEW_NOTE)
		{
			m_OldLeftVolume = m_OldRightVolume = 0;
			m_FilterCutoff = -1;
		}

		if (m_Flags & (FLAG_UPDATE_MIXER_VOLUME | FLAG_LOOP_CHANGED | FLAG_PAN_CHANGED))
		{
			// A slave that has been let go keeps the filter it had, the cutoff in the high byte of the volume envelope node and the resonance in the high byte of the MIDI bank
			uint8 FilterQ;
			if (m_HostChannelNum & HOST_DISOWNED)
			{
				FilterQ = uint8(m_MIDIBank >> 8);
			}
			else
			{
				const uint8 FilterCutoff = m_pSequencer->GetFilterParameter(m_HostChannelNum);
				FilterQ = m_pSequencer->GetFilterParameter(F_MOD_MAX_CHANNELS + m_HostChannelNum);

				m_VolumeEnv.m_CurNode = uint16((FilterCutoff << 8) | (m_VolumeEnv.m_CurNode & 0x00FF));
				m_MIDIBank = uint16((FilterQ << 8) | (m_MIDIBank & 0x00FF));
			}

			// The filter envelope (0 - 255) times the cutoff (0 - 127). A filter that opens fully keeps the coefficients it had
			const int FilterFreqValue = (m_MIDIBank & 0x00FF) * uint8(m_VolumeEnv.m_CurNode >> 8);
			if (FilterFreqValue != 127 * 255 || FilterQ != 0)
			{
				m_FilterCutoff = int16(FilterFreqValue);
				m_FilterQ = FilterQ;
			}

			const int MixVolume = GetSong()->GetMixVolume();

			if (m_Flags & FLAG_CHANNEL_MUTED)
			{
				m_LeftVolume = m_RightVolume = 0;
			}
			else if (!GetSong()->HasFlag(FModuleChannel_IT::SONG_FLAG_STEREO))
			{
				m_LeftVolume = m_RightVolume = m_FinalVolume32768 * MixVolume >> 8;
			}
			else if (m_FinalPan == PAN_SURROUND)
			{
				m_LeftVolume = m_RightVolume = m_FinalVolume32768 * MixVolume >> 9;
			}
			else
			{
				m_LeftVolume = (64 - m_FinalPan) * MixVolume * m_FinalVolume32768 >> 14;
				m_RightVolume = m_FinalPan * MixVolume * m_FinalVolume32768 >> 14;
			}

			// IT2 picks the mix routine here and keeps it on the other ticks
			m_bZeroVolumeMix = m_LeftVolume == 0 && m_RightVolume == 0 && m_OldLeftVolume == 0 && m_OldRightVolume == 0;
		}

		// IT2 clears the flags of a slave that does not move
		if (m_Delta32 != 0)
		{
			if (m_bZeroVolumeMix)
			{
				StepZeroVolume(uint32(nMixSamples));
			}
			else
			{
				const bool bSurround = m_FinalPan == PAN_SURROUND;
				int32 DestinationL = m_LeftVolume;
				int32 DestinationR = m_RightVolume;

				// Compensate for the upwards ramp
				if (DestinationL >= m_OldLeftVolume)
					DestinationL += 255;
				if (DestinationR >= m_OldRightVolume)
					DestinationR += 255;

				const uint32 nMixed = StepMixed(uint32(nMixSamples));
				RampVolume(m_OldLeftVolume, DestinationL, nMixed);
				if (!bSurround)
					RampVolume(m_OldRightVolume, DestinationR, nMixed);
			}
		}

		m_Flags &= ~(FLAG_RECALC_PAN | FLAG_RECALC_VOLUME | FLAG_FREQ_CHANGE | FLAG_UPDATE_MIXER_VOLUME | FLAG_NEW_NOTE | FLAG_NOTE_STOP | FLAG_LOOP_CHANGED | FLAG_PAN_CHANGED);
	}

	// The log reads the filter after the mix
	if (IsPlaying())
		SetResonantFilter(m_FilterCutoff, m_FilterCutoff >= 0 ? m_FilterQ : 0);

	m_MixedPosition = m_SamplingPosition;
}

// ----------------------------------------------------------------
// Function:	RestoreTickValues
// Description:	N/A
// ----------------------------------------------------------------
void FModuleVirtualChannel_IT::RestoreTickValues()
{
	if (m_Flags & FLAG_CHAN_ON)
	{
		if (m_Volume != m_VolumeSet)
		{
			m_Volume = m_VolumeSet;
			m_Flags |= FLAG_RECALC_VOLUME;
		}

		if (m_Frequency != m_FrequencySet)
		{
			m_Frequency = m_FrequencySet;
			m_Flags |= FLAG_FREQ_CHANGE;
		}
	}
}

// ----------------------------------------------------------------
// Function:	CopySlave
// Description:	N/A
// ----------------------------------------------------------------
void FModuleVirtualChannel_IT::CopySlave(const FModuleVirtualChannel_IT& Source)
{
	// The voice and what the log has seen of it belong to the virtual channel
	FModuleVirtualChannel_IT Copy = Source;
	static_cast<FModuleVirtualChannel&>(Copy) = *this;
	Copy.m_MixedPosition = m_MixedPosition;
	Copy.m_LastVolumeL = m_LastVolumeL;
	Copy.m_LastVolumeR = m_LastVolumeR;

	*this = Copy;
}

// ----------------------------------------------------------------
// Function:	GetMacroValue
// Description:	N/A
// ----------------------------------------------------------------
int FModuleVirtualChannel_IT::GetMacroValue(int Letter, int GlobalVolume) const
{
	// A pan of 0 - 64 or surround as 0 - 127 and 64
	const auto GetPanValue = [](int Pan)
	{
		int Value = uint8(Pan * 2);
		if (Value >= 128)
			Value--;
		if (Value >= 128)
			Value = 64;

		return Value;
	};

	// IT2 sends 0 for the MIDI bank FF
	const auto GetBankValue = [](int Bank)
	{
		return Bank == 0xFF ? 0 : Bank;
	};

	switch (Letter)
	{
		case 'n':
			return m_Note;
		case 'm':
			return m_bLoopBackwards ? 1 : 0;
		case 'v':
		{
			if (m_Flags & FLAG_CHANNEL_MUTED)
				return 0;

			const uint16 Volume = uint16((m_VolumeSet * GlobalVolume * m_ChannelVolume) >> 4);
			const uint8 Velocity = uint8((Volume * m_SampleVolume) >> 15);

			return Velocity == 0 ? 1 : Velocity >= 128 ? Velocity - 1 : Velocity;
		}
		case 'u':
			if (m_Flags & FLAG_CHANNEL_MUTED)
				return 0;

			return m_FinalVolume128 == 0 ? 1 : m_FinalVolume128 >= 128 ? m_FinalVolume128 - 1 : m_FinalVolume128;
		case 'h':
			return m_HostChannelNum & 0x7F;
		case 'x':
			return GetPanValue(m_Pan);
		case 'y':
			return GetPanValue(m_ShowPan);
		case 'p':
			return 0;
		case 'b':
			return GetBankValue(m_MIDIBank & 0xFF);
		case 'a':
			return GetBankValue(m_MIDIBank >> 8);
		default:
			return -1;
	}
}

// ----------------------------------------------------------------
// Function:	PitchSlideUp
// Description:	N/A
// ----------------------------------------------------------------
void FModuleVirtualChannel_IT::PitchSlideUp(int SlideValue)
{
	if (GetSong()->HasFlag(FModuleChannel_IT::SONG_FLAG_LINEAR_SLIDES))
		PitchSlideUpLinear(SlideValue);
	else
		PitchSlideUpAmiga(SlideValue);
}

// ----------------------------------------------------------------
// Function:	PitchSlideUpLinear
// Description:	N/A
// ----------------------------------------------------------------
void FModuleVirtualChannel_IT::PitchSlideUpLinear(int SlideValue)
{
	F_ASSERT(SlideValue >= -1024 && SlideValue <= 1024);

	m_Flags |= FLAG_FREQ_CHANGE;

	if (SlideValue < 0)
	{
		SlideValue = -SlideValue;
		const uint32 Multiplier = SlideValue <= 15 ? FModuleUtil::ms_aITFineLinearSlideDownTable[SlideValue] : FModuleUtil::ms_aITLinearSlideDownTable[SlideValue >> 2];
		m_Frequency = uint32(uint64(m_Frequency) * Multiplier >> 16);
	}
	else
	{
		const uint32 Multiplier = SlideValue <= 15 ? FModuleUtil::ms_aITFineLinearSlideUpTable[SlideValue] : FModuleUtil::ms_aITLinearSlideUpTable[SlideValue >> 2];
		const uint64 Frequency = uint64(m_Frequency) * Multiplier >> 16;

		// IT2 cuts the note when the frequency no longer fits in 32 bits
		if (Frequency > 0xFFFFFFFF)
			CutSlide();
		else
			m_Frequency = uint32(Frequency);
	}
}

// ----------------------------------------------------------------
// Function:	PitchSlideUpAmiga
// Description:	N/A
// ----------------------------------------------------------------
void FModuleVirtualChannel_IT::PitchSlideUpAmiga(int SlideValue)
{
	constexpr uint32 PeriodBase = 1712 * 8363;

	m_Flags |= FLAG_FREQ_CHANGE;

	if (SlideValue < 0)
	{
		// IT2 never cuts a slide down and keeps the frequency when the division overflows
		uint64 FreqSlide = uint64(m_Frequency) * uint32(-SlideValue) + PeriodBase;
		uint32 Shift = 0;
		while (FreqSlide > 0xFFFFFFFF)
		{
			FreqSlide >>= 1;
			Shift++;
		}

		const uint32 Divisor = uint32(FreqSlide);
		const uint64 Dividend = uint64(m_Frequency) * PeriodBase >> Shift;
		if (Divisor > Dividend >> 32)
			m_Frequency = uint32(Dividend / Divisor);
	}
	else
	{
		// IT2 compares the period unsigned
		const uint64 FreqSlide = uint64(m_Frequency) * uint32(SlideValue);
		if (FreqSlide >= PeriodBase)
		{
			CutSlide();
			return;
		}

		const uint32 Divisor = PeriodBase - uint32(FreqSlide);
		const uint64 Dividend = uint64(m_Frequency) * PeriodBase;
		if (Divisor <= Dividend >> 32)
		{
			CutSlide();
			return;
		}

		m_Frequency = uint32(Dividend / Divisor);
	}
}

// ----------------------------------------------------------------
// Function:	UpdateAutoVibrato
// Description:	N/A
// ----------------------------------------------------------------
void FModuleVirtualChannel_IT::UpdateAutoVibrato()
{
	const FModuleVibrato& Vibrato = m_pSample->m_Vibrato;
	if (Vibrato.m_Depth == 0)
		return;

	m_AutoVibratoDepth = uint16(m_AutoVibratoDepth + Vibrato.m_Sweep);
	if (m_AutoVibratoDepth >> 8 > Vibrato.m_Depth)
		m_AutoVibratoDepth = uint16((Vibrato.m_Depth << 8) | (m_AutoVibratoDepth & 0xFF));

	if (Vibrato.m_Rate == 0)
		return;

	int VibratoData;
	if (Vibrato.m_Type == 3)
	{
		VibratoData = (m_pSequencer->GenerateRandom() & 127) - 64;
	}
	else
	{
		m_AutoVibratoPos = uint8(m_AutoVibratoPos + Vibrato.m_Rate);
		VibratoData = FModuleUtil::ms_aITFineWaveformTable[(FMin<int>(Vibrato.m_Type, 2) << 8) + m_AutoVibratoPos];
	}

	// IT2 multiplies by the depth as a signed byte and keeps 16 bits of the result times 4
	const int16 Product = int16(uint16((VibratoData * int8(m_AutoVibratoDepth >> 8)) << 2));
	if (Product != 0)
		PitchSlideUpLinear(Product >> 8);
}

// ----------------------------------------------------------------
// Function:	GetLoopInformation
// Description:	N/A
// ----------------------------------------------------------------
void FModuleVirtualChannel_IT::GetLoopInformation()
{
	const FModuleSample& Sample = *m_pSample;
	const bool bLoop = Sample.m_LoopMode != FModuleWaveform::LLoopMode::NONE;
	const bool bSustainLoop = Sample.m_SustainLoopMode != FModuleWaveform::LLoopMode::NONE;
	const bool bNoteOff = (m_Flags & FLAG_NOTE_OFF) != 0;

	FModuleWaveform::LLoopMode LoopMode;
	int32 LoopBegin;
	int32 LoopEnd;
	if (bSustainLoop && !bNoteOff)
	{
		LoopMode = Sample.m_SustainLoopMode;
		LoopBegin = Sample.m_SustainLoopStart;
		LoopEnd = Sample.m_SustainLoopEnd;
	}
	else if (bLoop)
	{
		LoopMode = Sample.m_LoopMode;
		LoopBegin = Sample.m_LoopStart;
		LoopEnd = Sample.m_LoopEnd;
	}
	else
	{
		LoopMode = FModuleWaveform::LLoopMode::NONE;
		LoopBegin = 0;
		LoopEnd = Sample.m_nSamples;
	}

	if (m_LoopMode != LoopMode || m_LoopBegin != LoopBegin || m_LoopEnd != LoopEnd)
	{
		m_LoopMode = LoopMode;
		m_LoopBegin = LoopBegin;
		m_LoopEnd = LoopEnd;
		m_Flags |= FLAG_LOOP_CHANGED;
	}
}

// ----------------------------------------------------------------
// Function:	EndSample
// Description:	N/A
// ----------------------------------------------------------------
void FModuleVirtualChannel_IT::EndSample()
{
	m_Flags = FLAG_NOTE_STOP;

	if (!(m_HostChannelNum & HOST_DISOWNED))
		m_pHost->m_Flags &= ~FModuleChannel_IT::FLAG_CHANNEL_ON;
}

// ----------------------------------------------------------------
// Function:	CutSlide
// Description:	N/A
// ----------------------------------------------------------------
void FModuleVirtualChannel_IT::CutSlide()
{
	m_Flags |= FLAG_NOTE_STOP;
	m_pHost->m_Flags &= ~FModuleChannel_IT::FLAG_CHANNEL_ON;
}

// ----------------------------------------------------------------
// Function:	StepPosition
// Description:	N/A
// ----------------------------------------------------------------
void FModuleVirtualChannel_IT::StepPosition(int32 Delta, uint32 nSamples)
{
	const int64 Position = (int64(m_SamplingPosition) << 16) + int64(m_Frac32) + int64(Delta) * int64(nSamples);
	m_SamplingPosition = int32(Position >> 16);
	m_Frac32 = uint32(Position & 0xFFFF);
}

// ----------------------------------------------------------------
// Function:	StepZeroVolume
// Description:	Step the position of a zero volume slave without mixing it
// ----------------------------------------------------------------
void FModuleVirtualChannel_IT::StepZeroVolume(uint32 nSamples)
{
	const uint32 LoopLength = uint32(m_LoopEnd - m_LoopBegin);
	if (int32(LoopLength) <= 0)
		return;

	const uint64 Delta = uint64(m_Delta32) * nSamples;
	const uint32 IntSamples = uint32(Delta >> 16);
	const uint16 FracSamples = uint16(Delta & 0xFFFF);

	if (m_LoopMode == FModuleWaveform::LLoopMode::BIDIRECTIONAL)
	{
		if (m_bLoopBackwards)
		{
			m_Frac32 -= FracSamples;
			m_SamplingPosition += int32(m_Frac32) >> 16;
			m_SamplingPosition -= IntSamples;
			m_Frac32 &= 0xFFFF;

			if (m_SamplingPosition <= m_LoopBegin)
			{
				const uint32 NewLoopPos = uint32(m_LoopBegin - m_SamplingPosition) % (LoopLength << 1);
				if (NewLoopPos >= LoopLength)
				{
					m_SamplingPosition = (m_LoopEnd - 1) - int32(NewLoopPos - LoopLength);
				}
				else
				{
					m_bLoopBackwards = false;
					m_SamplingPosition = m_LoopBegin + int32(NewLoopPos);
					m_Frac32 = uint16(0 - m_Frac32);
				}
			}
		}
		else
		{
			m_Frac32 += FracSamples;
			m_SamplingPosition += m_Frac32 >> 16;
			m_SamplingPosition += IntSamples;
			m_Frac32 &= 0xFFFF;

			// IT2 compares with a strict greater than
			if (uint32(m_SamplingPosition) > uint32(m_LoopEnd))
			{
				const uint32 NewLoopPos = uint32(m_SamplingPosition - m_LoopEnd) % (LoopLength << 1);
				if (NewLoopPos >= LoopLength)
				{
					m_SamplingPosition = m_LoopBegin + int32(NewLoopPos - LoopLength);
				}
				else
				{
					m_SamplingPosition = (m_LoopEnd - 1) - int32(NewLoopPos);
					m_bLoopBackwards = true;
					m_Frac32 = uint16(0 - m_Frac32);
				}
			}
		}
	}
	else if (m_LoopMode == FModuleWaveform::LLoopMode::FORWARD)
	{
		m_Frac32 += FracSamples;
		m_SamplingPosition += m_Frac32 >> 16;
		m_Frac32 &= 0xFFFF;
		m_SamplingPosition += IntSamples;

		if (uint32(m_SamplingPosition) >= uint32(m_LoopEnd))
			m_SamplingPosition = m_LoopBegin + int32(uint32(m_SamplingPosition - m_LoopEnd) % LoopLength);
	}
	else
	{
		uint32 SamplingPosition = uint32(m_SamplingPosition);
		m_Frac32 += FracSamples;
		SamplingPosition += m_Frac32 >> 16;
		m_Frac32 &= 0xFFFF;
		SamplingPosition += IntSamples;

		if (SamplingPosition >= uint32(m_LoopEnd))
			EndSample();
		else
			m_SamplingPosition = int32(SamplingPosition);
	}
}

// ----------------------------------------------------------------
// Function:	StepMixed
// Description:	Step the position of a mixed slave
// ----------------------------------------------------------------
uint32 FModuleVirtualChannel_IT::StepMixed(uint32 nSamples)
{
	const uint32 LoopLength = uint32(m_LoopEnd - m_LoopBegin);
	if (int32(LoopLength) <= 0)
		return 0;

	uint32 nBlock = nSamples;

	if (m_LoopMode == FModuleWaveform::LLoopMode::BIDIRECTIONAL)
	{
		while (nBlock > 0)
		{
			uint32 nMix;
			int32 Delta;
			if (m_bLoopBackwards)
			{
				if (m_SamplingPosition == m_LoopBegin)
				{
					m_bLoopBackwards = false;
					m_Frac32 = uint16(0 - m_Frac32);
					nMix = uint32((m_LoopEnd - 1) - m_SamplingPosition);
					nMix = uint32((((uint64(nMix) << 16) | uint16(m_Frac32 ^ 0xFFFF)) / m_Delta32) + 1);
					Delta = int32(m_Delta32);
				}
				else
				{
					nMix = uint32(m_SamplingPosition - (m_LoopBegin + 1));
					nMix = uint32((((uint64(nMix) << 16) | uint16(m_Frac32)) / m_Delta32) + 1);
					Delta = int32(0 - m_Delta32);
				}
			}
			else
			{
				nMix = uint32((m_LoopEnd - 1) - m_SamplingPosition);
				nMix = uint32((((uint64(nMix) << 16) | uint16(m_Frac32 ^ 0xFFFF)) / m_Delta32) + 1);
				Delta = int32(m_Delta32);
			}

			nMix = FMin(nMix, nBlock);
			nBlock -= nMix;
			StepPosition(Delta, nMix);

			if (m_bLoopBackwards)
			{
				if (m_SamplingPosition <= m_LoopBegin)
				{
					const uint32 NewLoopPos = uint32(m_LoopBegin - m_SamplingPosition) % (LoopLength << 1);
					if (NewLoopPos >= LoopLength)
					{
						m_SamplingPosition = (m_LoopEnd - 1) - int32(NewLoopPos - LoopLength);
						if (m_SamplingPosition == m_LoopBegin)
						{
							m_bLoopBackwards = false;
							m_Frac32 = uint16(0 - m_Frac32);
						}
					}
					else
					{
						m_bLoopBackwards = false;
						m_SamplingPosition = m_LoopBegin + int32(NewLoopPos);
						m_Frac32 = uint16(0 - m_Frac32);
					}
				}
			}
			else if (uint32(m_SamplingPosition) >= uint32(m_LoopEnd))
			{
				const uint32 NewLoopPos = uint32(m_SamplingPosition - m_LoopEnd) % (LoopLength << 1);
				if (NewLoopPos >= LoopLength)
				{
					m_SamplingPosition = m_LoopBegin + int32(NewLoopPos - LoopLength);
				}
				else
				{
					m_SamplingPosition = (m_LoopEnd - 1) - int32(NewLoopPos);
					if (m_SamplingPosition != m_LoopBegin)
					{
						m_bLoopBackwards = true;
						m_Frac32 = uint16(0 - m_Frac32);
					}
				}
			}
		}
	}
	else if (m_LoopMode == FModuleWaveform::LLoopMode::FORWARD)
	{
		while (nBlock > 0)
		{
			uint32 nMix = uint32((m_LoopEnd - 1) - m_SamplingPosition);
			nMix = uint32((((uint64(nMix) << 16) | uint16(m_Frac32 ^ 0xFFFF)) / m_Delta32) + 1);
			nMix = FMin(nMix, nBlock);
			nBlock -= nMix;
			StepPosition(int32(m_Delta32), nMix);

			if (uint32(m_SamplingPosition) >= uint32(m_LoopEnd))
				m_SamplingPosition = m_LoopBegin + int32(uint32(m_SamplingPosition - m_LoopEnd) % LoopLength);
		}
	}
	else
	{
		// IT2 neither mixes nor stops a slave that starts past the sample end
		if ((int64(m_SamplingPosition) << 16) + int64(m_Frac32) > int64(m_LoopEnd) << 16)
			return 0;

		while (nBlock > 0)
		{
			uint32 nMix = uint32((m_LoopEnd - 1) - m_SamplingPosition);
			nMix = uint32((((uint64(nMix) << 16) | uint16(m_Frac32 ^ 0xFFFF)) / m_Delta32) + 1);
			nMix = FMin(nMix, nBlock);
			nBlock -= nMix;
			StepPosition(int32(m_Delta32), nMix);

			if (uint32(m_SamplingPosition) >= uint32(m_LoopEnd))
			{
				EndSample();
				break;
			}
		}
	}

	return nSamples - nBlock;
}

// ----------------------------------------------------------------
// Function:	GetSong
// Description:	N/A
// ----------------------------------------------------------------
const FModuleSong_IT* FModuleVirtualChannel_IT::GetSong() const
{
	return m_pSequencer->GetSong();
}

// ----------------------------------------------------------------
// Function:	RampVolume
// Description:	N/A
// ----------------------------------------------------------------
void FModuleVirtualChannel_IT::RampVolume(int32& rVolume, int32 Destination, uint32 nSamples)
{
	for (uint32 i = 0; i < nSamples; i++)
	{
		const int32 Step = (Destination - rVolume) >> 8;
		if (Step == 0)
			break;

		rVolume += Step;
	}
}

// ----------------------------------------------------------------
// Function:	UpdateEnvelope
// Description:	N/A
// ----------------------------------------------------------------
bool FModuleVirtualChannel_IT::UpdateEnvelope(const FModuleInstrument::LEnvelope& Envelope, LEnvelopeState& rState, bool bSustainReleased)
{
	// IT2 compares the ticks unsigned
	if (rState.m_Tick < rState.m_NextTick)
	{
		rState.m_Tick++;
		rState.m_Value += rState.m_Delta;
		return false;
	}

	const FModuleInstrument::LEnvelopePoint* aPoints = Envelope.m_aPoints;
	const int iNode = rState.m_CurNode & 0xFF;
	const int iNextNode = iNode + 1;

	// IT2 reads the value as an unsigned byte
	rState.m_Value = int32(uint8(aPoints[iNode].y)) << 16;

	if (Envelope.m_Flags & (FModuleInstrument::ENVELOPE_FLAG_LOOP | FModuleInstrument::ENVELOPE_FLAG_SUSTAIN))
	{
		int LoopBegin = Envelope.m_iLoopStart;
		int LoopEnd = Envelope.m_iLoopEnd;
		bool bLooping = true;

		// The sustain loop plays until the note is released, then the normal loop if there is one
		if (Envelope.m_Flags & FModuleInstrument::ENVELOPE_FLAG_SUSTAIN)
		{
			if (!bSustainReleased)
			{
				LoopBegin = Envelope.m_iSustainStart;
				LoopEnd = Envelope.m_iSustainEnd;
			}
			else if (!(Envelope.m_Flags & FModuleInstrument::ENVELOPE_FLAG_LOOP))
			{
				bLooping = false;
			}
		}

		if (bLooping && iNextNode > LoopEnd)
		{
			rState.m_CurNode = uint16((rState.m_CurNode & 0xFF00) | LoopBegin);
			rState.m_Tick = rState.m_NextTick = aPoints[LoopBegin].x;
			return false;
		}
	}

	if (iNextNode >= Envelope.m_nPoints)
		return true;

	const uint16 NodeTick = aPoints[iNode].x;
	rState.m_NextTick = aPoints[iNextNode].x;
	rState.m_Tick = uint16(NodeTick + 1);

	// IT2 divides the magnitude of a signed byte delta by an unsigned tick delta
	uint16 TickDelta = uint16(rState.m_NextTick - NodeTick);
	if (TickDelta == 0)
		TickDelta = 1;

	const int Delta = int8(uint8(aPoints[iNextNode].y) - uint8(aPoints[iNode].y));
	const int32 Step = int32((uint32(Delta < 0 ? -Delta : Delta) << 16) / TickDelta);
	rState.m_Delta = Delta < 0 ? -Step : Step;
	rState.m_CurNode = uint16((rState.m_CurNode & 0xFF00) | iNextNode);

	return false;
}
