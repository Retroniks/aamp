// ----------------------------------------------------------------
// File: mod_instrument.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <framework/base/memory/memory.h>
#include <framework/audio/base/audiodrv.h>
#include "mod.h"

// ----------------------------------------------------------------
// Function:	FModuleSample
// Description:	N/A
// ----------------------------------------------------------------
FModuleSample::FModuleSample()
{
	m_LoopMode = FModuleWaveform::LOOP_NONE;
	m_SustainLoopMode = FModuleWaveform::LOOP_NONE;
	m_nSamples = 0;
	m_LoopStart = 0;
	m_LoopEnd = 0;
	m_SustainLoopStart = 0;
	m_SustainLoopEnd = 0;
	m_FineTune = 0;
	m_Volume = 0;
	m_GlobalVolume = 64;
	m_Panning = 0;
	m_RelativeNote = 0;
	m_bPanning = false;
	m_bValid = false;
}

// ----------------------------------------------------------------
// Function:	~FModuleSample
// Description:	N/A
// ----------------------------------------------------------------
FModuleSample::~FModuleSample()
{
}

// ----------------------------------------------------------------
// Function:	Prepare
// Description:	N/A
// ----------------------------------------------------------------
void FModuleSample::Prepare()
{
	if (!m_bValid || m_nSamples == 0)
	{
		m_Waveform.Destroy();
		m_bValid = false;
		return;
	}

	// Sanity checks
	if (m_LoopMode != FModuleWaveform::LOOP_NONE)
	{
		if (m_LoopEnd > m_nSamples)
		{
			FLog::Warning("Loop end out of range, clamping");
			m_LoopEnd = m_nSamples;
		}

		if (m_LoopEnd <= m_LoopStart)
		{
			FLog::Warning("Invalid loop points, disable looping");
			m_LoopMode = FModuleWaveform::LOOP_NONE;
		}
	}

	if (m_SustainLoopMode != FModuleWaveform::LOOP_NONE)
	{
		if (m_SustainLoopEnd > m_nSamples)
		{
			FLog::Warning("Sustain loop end out of range, clamping");
			m_SustainLoopEnd = m_nSamples;
		}

		if (m_SustainLoopEnd <= m_SustainLoopStart)
		{
			FLog::Warning("Invalid sustain loop points, disable sustain looping");
			m_SustainLoopMode = FModuleWaveform::LOOP_NONE;
		}
	}

	m_Waveform.Create(m_LoopMode, m_LoopStart, m_LoopEnd, m_SustainLoopMode, m_SustainLoopStart, m_SustainLoopEnd);
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

// ----------------------------------------------------------------
// Function:	LEnvelope
// Description:	N/A
// ----------------------------------------------------------------
FModuleInstrument::LEnvelope::LEnvelope()
{
	FMemory::Zero(m_aPoints, sizeof(m_aPoints));
	m_nPoints = 0;
	m_iSustainStart = 0;
	m_iSustainEnd = 0;
	m_iLoopStart = 0;
	m_iLoopEnd = 0;
	m_Flags = 0;
}

// ----------------------------------------------------------------
// Function:	FModuleInstrument
// Description:	N/A
// ----------------------------------------------------------------
FModuleInstrument::FModuleInstrument()
{
	m_FadeOut = 0;
	m_NewNoteAction = NNA_CUT;
	m_DuplicateCheckType = DCT_OFF;
	m_DuplicateCheckAction = DCA_CUT;
	m_PitchPanSeparation = 0;
	m_PitchPanCenter = 0;
	m_GlobalVolume = 128;
	m_Panning = 32;
	m_RandomVolume = 0;
	m_RandomPanning = 0;
	m_FilterCutoff = 0;
	m_FilterResonance = 0;
	m_MIDIChannel = 0;
	m_MIDIProgram = 0;
	m_bPanning = false;
	m_bAdlib = false;
	m_bValid = false;

	// Every note plays itself on the first sample
	for (int i = 0; i < F_MOD_MAX_NOTES; i++)
		m_aKeyboard[i].m_Note = uint8(i);
}

// ----------------------------------------------------------------
// Function:	~FModuleInstrument
// Description:	N/A
// ----------------------------------------------------------------
FModuleInstrument::~FModuleInstrument()
{
}

// ----------------------------------------------------------------
// Function:	Prepare
// Description:	N/A
// ----------------------------------------------------------------
void FModuleInstrument::Prepare()
{
	// The song prepares the samples
	if (!m_bValid)
		DestroySamples();
}

// ----------------------------------------------------------------
// Function:	AllocateSamples
// Description:	N/A
// ----------------------------------------------------------------
void FModuleInstrument::AllocateSamples(FArray<FUniquePtr<FModuleSample>>& rSongSamples, int n)
{
	m_Samples.SetNum(n);

	for (int i = 0; i < n; i++)
	{
		m_Samples[i] = new FModuleSample;
		rSongSamples.PushBack(FUniquePtr<FModuleSample>(m_Samples[i]));
	}
}

// ----------------------------------------------------------------
// Function:	DestroySamples
// Description:	N/A
// ----------------------------------------------------------------
void FModuleInstrument::DestroySamples()
{
	m_Samples.ClearAndDeallocate();
}

// ----------------------------------------------------------------
// Function:	AssignSongSamples
// Description:	N/A
// ----------------------------------------------------------------
void FModuleInstrument::AssignSongSamples(const FArray<FUniquePtr<FModuleSample>>& rSongSamples)
{
	m_Samples.SetNum(rSongSamples.GetNum());

	for (int i = 0; i < rSongSamples.GetNum(); i++)
		m_Samples[i] = rSongSamples[i].GetPtr();
}

// ----------------------------------------------------------------
// Function:	IsValidSample
// Description:	N/A
// ----------------------------------------------------------------
bool FModuleInstrument::IsValidSample(int iSample) const
{
	if (!m_Samples.IsValidIndex(iSample))
		return false;

	return m_Samples[iSample]->m_bValid;
}
