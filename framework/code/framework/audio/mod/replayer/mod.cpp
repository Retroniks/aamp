// ----------------------------------------------------------------
// File: mod.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <framework/base/container/bitarray.h>
#include <framework/base/hash/hash.h>
#include <framework/base/io/stream.h>
#include <framework/base/text/textencoding.h>
#include "mod.h"
#include "mod_load.h"

// ----------------------------------------------------------------
// Struct:		FModuleFormat
// Description:	Loader of each file format
// ----------------------------------------------------------------
struct FModuleFormat
{
	uint32 m_FormatHash;
	bool (*m_pfnLoad)(FUniquePtr<FModuleSong>&, FReader&, const FModulePreferences&, FModuleInfo*);
};

constexpr FModuleFormat MODULE_FORMATS[] =
{
	{ FHash32("mod"), FModuleSongLoader::LoadMOD },
	{ FHash32("mtm"), FModuleSongLoader::LoadMTM },
	{ FHash32("s3m"), FModuleSongLoader::LoadS3M },
	{ FHash32("it"), FModuleSongLoader::LoadIT },
	{ FHash32("xm"), FModuleSongLoader::LoadXM },
	{ FHash32("psm"), FModuleSongLoader::LoadPSM },
	{ FHash32("stm"), FModuleSongLoader::LoadSTM },
	{ FHash32("669"), FModuleSongLoader::Load669 },
	{ FHash32("ptm"), FModuleSongLoader::LoadPTM },
	{ FHash32("mdl"), FModuleSongLoader::LoadMDL },
	{ FHash32("ult"), FModuleSongLoader::LoadULT },
	{ FHash32("dmf"), FModuleSongLoader::LoadDMF },
};

// ----------------------------------------------------------------
// Function:	ConvertInfoText
// Description:	Converts the text of the module to UTF-8
// ----------------------------------------------------------------
static void ConvertInfoText(FModuleInfo& rInfo, const FModuleTracker Tracker)
{
	// Amiga = Latin-1, DOS = CP437
	FString (*const pfnConvertText)(const FString&) = Tracker == FModuleTracker::PROTRACKER ? FTextEncoding::ConvertLatin1ToUtf8 : FTextEncoding::ConvertCp437ToUtf8;

	rInfo.m_Name = pfnConvertText(rInfo.m_Name);
	rInfo.m_Comment = pfnConvertText(rInfo.m_Comment);
	rInfo.m_TrackerName = pfnConvertText(rInfo.m_TrackerName);

	for (FString& rName : rInfo.m_InstrumentNames)
		rName = pfnConvertText(rName);
}

// ----------------------------------------------------------------
// Function:	PrepareSample
// Description:	N/A
// ----------------------------------------------------------------
static void PrepareSample(FModuleSample& rSample)
{
	if (!rSample.m_bValid || rSample.m_nSamples == 0)
	{
		rSample.m_Waveform.Destroy();
		rSample.m_bValid = false;
		return;
	}

	// Sanity checks
	if (rSample.m_LoopMode != FModuleWaveform::LLoopMode::NONE)
	{
		if (rSample.m_LoopEnd > rSample.m_nSamples)
		{
			FLog::Warning("Loop end out of range, clamping");
			rSample.m_LoopEnd = rSample.m_nSamples;
		}

		if (rSample.m_LoopEnd <= rSample.m_LoopStart)
		{
			FLog::Warning("Invalid loop points, disable looping");
			rSample.m_LoopMode = FModuleWaveform::LLoopMode::NONE;
		}
	}

	if (rSample.m_SustainLoopMode != FModuleWaveform::LLoopMode::NONE)
	{
		if (rSample.m_SustainLoopEnd > rSample.m_nSamples)
		{
			FLog::Warning("Sustain loop end out of range, clamping");
			rSample.m_SustainLoopEnd = rSample.m_nSamples;
		}

		if (rSample.m_SustainLoopEnd <= rSample.m_SustainLoopStart)
		{
			FLog::Warning("Invalid sustain loop points, disable sustain looping");
			rSample.m_SustainLoopMode = FModuleWaveform::LLoopMode::NONE;
		}
	}

	rSample.m_Waveform.Create(rSample.m_LoopMode, rSample.m_LoopStart, rSample.m_LoopEnd, rSample.m_SustainLoopMode, rSample.m_SustainLoopStart, rSample.m_SustainLoopEnd);
}

// ----------------------------------------------------------------
// Function:	FModuleSong
// Description:	N/A
// ----------------------------------------------------------------
FModuleSong::FModuleSong(const FModuleTracker Tracker)
{
	m_Tracker = Tracker;
	FMemory::Fill(m_aAdlibChannel, sizeof(m_aAdlibChannel), 0xFF);
}

// ----------------------------------------------------------------
// Function:	Load
// Description:	N/A
// ----------------------------------------------------------------
FUniquePtr<FModuleSong> FModuleSong::Load(FReader& rStream, const FModulePreferences& Preferences, FModuleInfo* pModuleInfo)
{
	// Clear info
	if (pModuleInfo)
		*pModuleInfo = {};

	FUniquePtr<FModuleSong> Song;
	if (!rStream.IsReady())
		return Song;

	for (const FModuleFormat& Format : MODULE_FORMATS)
	{
		if (rStream.GetFormatHash() == Format.m_FormatHash)
		{
			// Loader creates the song once it knows the tracker and may fail after that
			if (Format.m_pfnLoad(Song, rStream, Preferences, pModuleInfo))
			{
				Song->Prepare();

				if (pModuleInfo != nullptr)
					ConvertInfoText(*pModuleInfo, Song->GetTracker());
			}
			else
			{
				Song.Reset();
			}
			break;
		}
	}

	return Song;
}

// ----------------------------------------------------------------
// Function:	Prepare
// Description:	N/A
// ----------------------------------------------------------------
void FModuleSong::Prepare()
{
	// Keep the loaded state of each sample and clear it to mark the samples a valid instrument uses
	FBitArray LoadedSamples(uint(m_Samples.GetNum()));
	for (int i = 0; i < m_Samples.GetNum(); i++)
	{
		LoadedSamples.SetBit(uint(i), m_Samples[i]->m_bValid);
		m_Samples[i]->m_bValid = false;
	}

	for (FUniquePtr<FModuleInstrument>& rInstrument : m_Instruments)
	{
		rInstrument->Prepare();

		for (int i = 0; i < rInstrument->GetNumSamples(); i++)
			rInstrument->GetSample(i).m_bValid = true;
	}

	// Prepare the used samples once in list order and free the rest
	for (int i = 0; i < m_Samples.GetNum(); i++)
	{
		FModuleSample& rSample = *m_Samples[i];
		rSample.m_bValid = rSample.m_bValid && LoadedSamples.GetBit(uint(i));
		PrepareSample(rSample);
	}

	if (m_nOrders <= 0 || m_Patterns.GetNum() <= 0)
		m_bLoaded = false;
}

// ----------------------------------------------------------------
// Function:	IsValidNote
// Description:	N/A
// ----------------------------------------------------------------
bool FModuleSong::IsValidNote(int iInstrument, int Note) const
{
	if (!IsValidInstrument(iInstrument))
		return false;

	const FModuleInstrument& Instrument = *m_Instruments[iInstrument];
	const int iSample = Instrument.GetSampleIndexForNote(Note);
	return Instrument.IsValidSample(iSample);
}

// ----------------------------------------------------------------
// Function:	IsValidInstrument
// Description:	N/A
// ----------------------------------------------------------------
bool FModuleSong::IsValidInstrument(int iInstrument) const
{
	return m_Instruments.IsValidIndex(iInstrument) && m_Instruments[iInstrument]->m_bValid && m_Instruments[iInstrument]->GetNumSamples() > 0;
}

// ----------------------------------------------------------------
// Function:	IsValidInstrumentSample
// Description:	N/A
// ----------------------------------------------------------------
bool FModuleSong::IsValidInstrumentSample(int iInstrument, int iSample) const
{
	if (!IsValidInstrument(iInstrument))
		return false;
	return GetInstrument(iInstrument).IsValidSample(iSample);
}

// ----------------------------------------------------------------
// Function:	AllocatePatterns
// Description:	N/A
// ----------------------------------------------------------------
void FModuleSong::AllocatePatterns(int n, int nStored)
{
	F_ASSERT(nStored >= 0 && nStored <= n);
	m_Patterns.SetNum(n);
	m_nStoredPatterns = uint16(nStored);
}
