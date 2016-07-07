// ----------------------------------------------------------------
// File: mod_load_xm.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <framework/base/stream/stream.h>
#include "mod_channel_ft2.h"
#include "mod.h"

// XM constants
enum
{
	XM_NOTE_KEY_OFF						= 96,

	XM_FLAG_LINEAR_FREQUENCY_TABLE		= F_BIT(0),

	XM_ENVELOPE_ON						= F_BIT(0),
	XM_ENVELOPE_SUSTAIN					= F_BIT(1),
	XM_ENVELOPE_LOOP					= F_BIT(2),

	XM_SAMPLE_FLAG_FORWARD_LOOP			= F_BIT(0),
	XM_SAMPLE_FLAG_PINGPONG_LOOP		= F_BIT(1),
	XM_SAMPLE_FLAG_FLAG_16BIT			= F_BIT(4),
	XM_SAMPLE_FLAG_FLAG_STEREO			= F_BIT(5), // Non-standard and not supported

	XM_PATTERN_ENTRY_PACKED				= F_BIT(7),
	XM_PATTERN_ENTRY_NOTE				= F_BIT(0),
	XM_PATTERN_ENTRY_INSTRUMENT			= F_BIT(1),
	XM_PATTERN_ENTRY_VOLUME_COLUMN		= F_BIT(2),
	XM_PATTERN_ENTRY_EFFECT				= F_BIT(3),
	XM_PATTERN_ENTRY_EFFECT_PARAM		= F_BIT(4),
};

// ----------------------------------------------------------------
// Struct:		XM_Header
// Description: N/A
// ----------------------------------------------------------------
struct XM_Header
{
	char	m_aIdentifier[17];
	char	m_aSongName[20];
	uint8	m_Dummy1A;
	char	m_aTrackerName[20];
	uint16	m_Version;
	uint32	m_HeaderSize;
	uint16	m_SongLength;
	uint16	m_RestartPosition;
	uint16	m_nChannels;
	uint16	m_nPatterns;
	uint16	m_nInstruments;
	uint16	m_Flags;
	uint16	m_Speed;
	uint16	m_Tempo;
};

// ----------------------------------------------------------------
// Struct:		XM_Sample
// Description: N/A
// ----------------------------------------------------------------
struct XM_Sample
{
	uint32	m_DataLength;
	int32	m_LoopStart;
	int32	m_LoopLength;
	uint8	m_Volume;
	sint8	m_FineTune;
	uint8	m_Flags;
	uint8	m_Panning;
	uint8	m_RelativeNote;
	uint8	m_Reserved;
	char	m_aName[22];
};

// ----------------------------------------------------------------
// Struct:		XM_EnvelopePoint
// Description: N/A
// ----------------------------------------------------------------
struct XM_EnvelopePoint
{
	uint16	x;
	uint16	y;
};

// ----------------------------------------------------------------
// Function:	XM_ComputeEnvelopeTable
// Description: N/A
// ----------------------------------------------------------------
static bool XM_ComputeEnvelopeTable(int nPoints, XM_EnvelopePoint pPoints[12], uint16& rTableSize, uint8 *&pTable)
{
	F_ASSERT(nPoints > 1);

	if (nPoints > 12)
	{
		FLog::Warning("XM: Too many envelope points");
		return false;
	}

	// Sometimes the first point is at x = 1. I don't know how that could be how that could happen but we snap it to 0
	pPoints[0].x = 0;

	// Validate: Some XM files have points with non-sense data but still plays well in FT2. We ignore these instruments
	for (int i = 0; i < nPoints - 1; i++)
	{
		if (pPoints[i + 1].x <= pPoints[i].x)
		{
			FLog::Warning("XM: Invalid envelope point, skipping");

			// 'i' was the last valid point
			nPoints = i + 1;
			if (nPoints < 2)
				return false;

			break;
		}
	}

	// Allocate table
	rTableSize = pPoints[nPoints - 1].x + 1;
	pTable = new uint8 [rTableSize];

	// Fill table with linear interpolated data
	int iPoint0 = 0;
	int iPoint1 = 1;

	for (int x = 0; x < rTableSize; x++)
	{
		if (x >= pPoints[iPoint1].x)
		{
			// Advance to next point
			if (++iPoint0 == nPoints - 1)
			{
				F_ASSERT(x == rTableSize - 1);
				pTable[x] = (uint8)pPoints[iPoint0].y;
				break;
			}

			iPoint1 = FMin(iPoint0 + 1, nPoints - 1);
		}

		const int dx = pPoints[iPoint1].x - pPoints[iPoint0].x;
		const int y0 = pPoints[iPoint0].y;
		const int y1 = pPoints[iPoint1].y;

		F_ASSERT(dx > 0);
		F_ASSERT(x >= pPoints[iPoint0].x && x < pPoints[iPoint1].x);

		pTable[x] = y0 + (y1 - y0) * (x - pPoints[iPoint0].x) / dx;
	}

	return true;
}

// ----------------------------------------------------------------
// Function:	XM_LoadPattern
// Description: N/A
// ----------------------------------------------------------------
static bool XM_LoadPattern(FInputStream& rStream, FModulePattern& rPattern, int nChannels)
{
	const auto PatternHeaderSize = rStream.ReadLE<uint32>();
	const auto PatternPackingType = rStream.ReadLE<uint8>();
	const auto PatternLength = rStream.ReadLE<uint16>();
	const auto PatternDataSize = rStream.ReadLE<uint16>();
	(void)PatternPackingType; // Unused

	if (PatternDataSize > 0)
	{
		const int nNotes = PatternLength * nChannels;
		FArray<FModuleNote> Notes;

		for (int j = 0; j < nNotes; j++)
		{
			FModuleNote Note;
			Note.m_Index = j;

			uint8 Mask;
			rStream.ReadLE(Mask);

			if (!(Mask & XM_PATTERN_ENTRY_PACKED))
			{
				Note.m_NoteNumber = Mask - 1;
				Mask = 0xFE;
			}
			if (Mask & XM_PATTERN_ENTRY_NOTE)
				Note.m_NoteNumber = rStream.ReadLE<uint8>() - 1;
			if (Mask & XM_PATTERN_ENTRY_INSTRUMENT)
				Note.m_iInstrument = rStream.ReadLE<uint8>() - 1;
			if (Mask & XM_PATTERN_ENTRY_VOLUME_COLUMN)
				Note.m_VolumeColumn = rStream.ReadLE<uint8>();
			if (Mask & XM_PATTERN_ENTRY_EFFECT)
				Note.m_Effect = rStream.ReadLE<uint8>();
			if (Mask & XM_PATTERN_ENTRY_EFFECT_PARAM)
				Note.m_EffectParam = rStream.ReadLE<uint8>();

			// Key Off
			if (Note.m_NoteNumber == XM_NOTE_KEY_OFF)
				Note.m_NoteNumber = F_MOD_NOTE_KEY_OFF;

			// Only add non-empty nodes
			if (!Note.IsEmpty())
				Notes.PushBack(Note);
		}

		rPattern.Construct(Notes, PatternLength);
	}
	else
		rPattern.ConstructEmpty(PatternLength);

	return true;
}

// ----------------------------------------------------------------
// Function:	XM_LoadInstrument
// Description: N/A
// ----------------------------------------------------------------
static bool XM_LoadInstrument(FInputStream& rStream, FModuleInstrument& rInstrument)
{
	fint StreamSampleOffset = rStream.GetPosition();
	uint32 InstrumentSize;
	int16 nSamples;

	rStream.ReadLE(InstrumentSize);
	rStream.Seek(F_SEEK_CURRENT, 23); // Skip instrument name and type
	rStream.ReadLE(nSamples);

	StreamSampleOffset += InstrumentSize;

	if (nSamples > 0)
	{
		rInstrument.m_bValid = true;

		uint32 SampleHeaderSize;
		uint8 nVolumeEnvelopePoints;
		uint8 VolumeSustainPoint;
		uint8 VolumeLoopStart;
		uint8 VolumeLoopEnd;
		uint8 nPanningEnvelopePoints;
		uint8 PanningSustainPoint;
		uint8 PanningLoopStart;
		uint8 PanningLoopEnd;
		XM_EnvelopePoint aVolumeEnvelopePoints[12], aPanningEnvelopePoints[12];

		rStream.ReadLE(SampleHeaderSize);
		rStream.Read(rInstrument.m_aNoteToSample, 96);
		rStream.Read(aVolumeEnvelopePoints, 48);
		rStream.Read(aPanningEnvelopePoints, 48);
		rStream.ReadLE(nVolumeEnvelopePoints);
		rStream.ReadLE(nPanningEnvelopePoints);
		rStream.ReadLE(VolumeSustainPoint);
		rStream.ReadLE(VolumeLoopStart);
		rStream.ReadLE(VolumeLoopEnd);
		rStream.ReadLE(PanningSustainPoint);
		rStream.ReadLE(PanningLoopStart);
		rStream.ReadLE(PanningLoopEnd);
		rStream.ReadLE(rInstrument.m_VolumeEnvelope.m_Flags);
		rStream.ReadLE(rInstrument.m_PanningEnvelope.m_Flags);
		rStream.ReadLE(rInstrument.m_Vibrato.m_Type);
		rStream.ReadLE(rInstrument.m_Vibrato.m_Sweep);
		rStream.ReadLE(rInstrument.m_Vibrato.m_Depth);
		rStream.ReadLE(rInstrument.m_Vibrato.m_Rate);
		rStream.ReadLE(rInstrument.m_FadeOut);

		// Check for invalid sample indices
		for (int i = 0; i < 96; i++)
		{
			if (rInstrument.m_aNoteToSample[i] >= nSamples)
			{
				rInstrument.m_bValid = false;
				break;
			}
		}

		// Check for invalid vibrato type
		if (rInstrument.m_Vibrato.m_Type > 3)
		{
			FLog::Warning("XM: Invalid instrument vibrato type");
			rInstrument.m_Vibrato.m_Type = 0;
		}

		// Volume envelope
		if (rInstrument.HasVolumeEnvelope() && nVolumeEnvelopePoints >= 2)
		{
			if (!XM_ComputeEnvelopeTable(nVolumeEnvelopePoints, aVolumeEnvelopePoints, rInstrument.m_VolumeEnvelope.m_TableSize, rInstrument.m_VolumeEnvelope.m_pTable))
				rInstrument.m_bValid = false;

			rInstrument.m_VolumeEnvelope.m_SustainPoint = aVolumeEnvelopePoints[VolumeSustainPoint].x;
			rInstrument.m_VolumeEnvelope.m_LoopStart = aVolumeEnvelopePoints[VolumeLoopStart].x;
			rInstrument.m_VolumeEnvelope.m_LoopEnd = aVolumeEnvelopePoints[VolumeLoopEnd].x;
		}
		else
			rInstrument.m_VolumeEnvelope.m_Flags = 0;

		// Panning envelope
		if (rInstrument.HasPanningEnvelope() && nPanningEnvelopePoints >= 2)
		{
			if (!XM_ComputeEnvelopeTable(nPanningEnvelopePoints, aPanningEnvelopePoints, rInstrument.m_PanningEnvelope.m_TableSize, rInstrument.m_PanningEnvelope.m_pTable))
				rInstrument.m_bValid = false;

			rInstrument.m_PanningEnvelope.m_SustainPoint = aPanningEnvelopePoints[PanningSustainPoint].x;
			rInstrument.m_PanningEnvelope.m_LoopStart = aPanningEnvelopePoints[PanningLoopStart].x;
			rInstrument.m_PanningEnvelope.m_LoopEnd = aPanningEnvelopePoints[PanningLoopEnd].x;
		}
		else
			rInstrument.m_PanningEnvelope.m_Flags = 0;

		// Load samples
		XM_Sample* pXMSamples = new XM_Sample [nSamples];

		// Seek to sample data
		rStream.Seek(F_SEEK_BEGIN, StreamSampleOffset);

		// Allocate samples
		rInstrument.AllocateSamples(nSamples);

		for (int j = 0; j < nSamples; j++)
		{
			// Read sample
			rStream.Read(pXMSamples[j]);

			FByteSwapLEtoCPU(pXMSamples[j].m_DataLength);
			FByteSwapLEtoCPU(pXMSamples[j].m_LoopStart);
			FByteSwapLEtoCPU(pXMSamples[j].m_LoopLength);

			// Check for unsupported stereo sample
			if (pXMSamples[j].m_Flags & XM_SAMPLE_FLAG_FLAG_STEREO)
			{
				FLog::Warning("XM: Non-standard stereo samples not supported");
				return false;
			}

			FModuleSample& rSample = rInstrument.GetSample(j);

			if (pXMSamples[j].m_DataLength > 0)
			{
				rSample.m_bValid = true;
				rSample.m_Volume = pXMSamples[j].m_Volume;
				rSample.m_Panning = pXMSamples[j].m_Panning;
				rSample.m_LoopStart = pXMSamples[j].m_LoopStart;
				rSample.m_LoopEnd = pXMSamples[j].m_LoopStart + pXMSamples[j].m_LoopLength;
				rSample.m_FineTune = pXMSamples[j].m_FineTune;
				rSample.m_RelativeNote = pXMSamples[j].m_RelativeNote;

				if (pXMSamples[j].m_Flags & XM_SAMPLE_FLAG_FORWARD_LOOP)
					rSample.m_PlayMode = FWaveform::PLAYMODE_LOOP_FORWARD;
				else if (pXMSamples[j].m_Flags & XM_SAMPLE_FLAG_PINGPONG_LOOP)
					rSample.m_PlayMode = FWaveform::PLAYMODE_LOOP_PINGPONG;
				else
					rSample.m_PlayMode = FWaveform::PLAYMODE_ONE_SHOT;
			}
			else
				rSample.m_bValid = false;
		}

		// Sample data
		FArrayPOD<int8> SampleData8;
		FArrayPOD<int16> SampleData16;

		for (int j = 0; j < nSamples; j++)
		{
			if (pXMSamples[j].m_DataLength > 0)
			{
				FModuleSample& rSample = rInstrument.GetSample(j);

				if (pXMSamples[j].m_Flags & XM_SAMPLE_FLAG_FLAG_16BIT)
				{
					// 16-bit sample data
					rSample.m_nSamples = pXMSamples[j].m_DataLength >> 1;

					SampleData16.SetNum(rSample.m_nSamples);
					SampleData16.SetMemoryZero();

					rStream.Read(SampleData16.GetPtr(), 2 * rSample.m_nSamples);

					// Byte swap and convert from delta to absolute
					int16 PCM = 0;
					for (auto& rData : SampleData16)
					{
						FByteSwapLEtoCPU(rData);
						PCM += rData;
						rData = PCM;
					}

					// Fix loop points in 16 bit
					rSample.m_LoopStart >>= 1;
					rSample.m_LoopEnd >>= 1;

					// Allocate waveform
					rSample.m_Waveform.Allocate(SampleData16.GetPtr(), rSample.m_nSamples);
				}
				else
				{
					// 8-bit sample data
					rSample.m_nSamples = pXMSamples[j].m_DataLength;

					SampleData8.SetNum(rSample.m_nSamples);
					SampleData8.SetMemoryZero();

					rStream.Read(SampleData8.GetPtr(), rSample.m_nSamples);

					// Convert from delta to absolute
					int8 PCM = 0;
					for (auto& rData : SampleData8)
					{
						PCM += rData;
						rData = PCM;
					}

					// Allocate waveform
					rSample.m_Waveform.Allocate(SampleData8.GetPtr(), rSample.m_nSamples);
				}
			}
		}

		F_SAFEARRAYDELETE(pXMSamples);
	}
	else
	{
		rInstrument.m_bValid = false;
		rStream.Seek(F_SEEK_BEGIN, StreamSampleOffset);
	}

	return true;
}

// ----------------------------------------------------------------
// Function:	LoadXM
// Description: N/A
// ----------------------------------------------------------------
bool FModuleSong::LoadXM(FInputStream& rStream, FModuleInfo* pModuleInfo)
{
	if (!rStream.IsReady())
		return false;

	// Read header
	XM_Header Header;
	rStream.Read(Header);
	
	FByteSwapLEtoCPU(Header.m_Dummy1A);
	FByteSwapLEtoCPU(Header.m_Version);
	FByteSwapLEtoCPU(Header.m_HeaderSize);
	FByteSwapLEtoCPU(Header.m_SongLength);
	FByteSwapLEtoCPU(Header.m_RestartPosition);
	FByteSwapLEtoCPU(Header.m_nChannels);
	FByteSwapLEtoCPU(Header.m_nPatterns);
	FByteSwapLEtoCPU(Header.m_nInstruments);
	FByteSwapLEtoCPU(Header.m_Flags);
	FByteSwapLEtoCPU(Header.m_Speed);
	FByteSwapLEtoCPU(Header.m_Tempo);

	// Check identifier
	if (FStringTools::Compare(Header.m_aIdentifier, "Extended Module: ", sizeof(Header.m_aIdentifier)))
		return false;

	// Check 0x1A
	if (Header.m_Dummy1A != 0x1A)
	{
		FLog::Warning("XM: 0x1A is 0x%X", Header.m_Dummy1A);
		return false;
	}

	// Check version
	if (Header.m_Version != 0x0104)
	{
		FLog::Warning("XM: Unsupported version (0x%X)", Header.m_Version);
		return false;
	}

	// Check limits
	if (Header.m_nChannels > F_MOD_MAX_CHANNELS || Header.m_SongLength > F_MOD_MAX_ORDERS)
		return false;

	// Read pattern orders
	rStream.Read(m_aOrders, 256);

	// Count used patterns
	int nUsedPatterns = 0;
	for (int i = 0; i < Header.m_SongLength; i++)
	{
		if (m_aOrders[i] + 1 > nUsedPatterns)
			nUsedPatterns = m_aOrders[i] + 1;
	}

	// Load patterns
	{
		rStream.Seek(F_SEEK_BEGIN, 60 + Header.m_HeaderSize);

		AllocatePatterns(FMax(Header.m_nPatterns, nUsedPatterns));

		for (int i = 0; i < Header.m_nPatterns; i++)
		{
			if (!XM_LoadPattern(rStream, m_Patterns[i], Header.m_nChannels))
				return false;
		}

		for (int i = Header.m_nPatterns; i < nUsedPatterns; i++)
			m_Patterns[i].ConstructEmpty(64); // Empty pattern with default length
	}

	// Load instruments
	{
		AllocateInstruments(Header.m_nInstruments);

		for (int i = 0; i < Header.m_nInstruments; i++)
		{
			if (!XM_LoadInstrument(rStream, m_Instruments[i]))
				return false;
		}
	}

	// Set initial panning
	for (int i = 0; i < F_MOD_MAX_CHANNELS; i++)
		m_aInitialPanning[i] = 128;

	// Initialize
	m_bLoaded = true;
	m_Tracker = FModuleSong::TRACKER_FT2;
	m_nOrders = Header.m_SongLength;
	m_nChannels = (uint8)Header.m_nChannels;
	m_FormatFlags = (Header.m_Flags & XM_FLAG_LINEAR_FREQUENCY_TABLE) ? FModuleChannel_FT2::FLAG_LINEAR_FREQUENCY_TABLE : 0;
	m_InitialTempo = (uint8)Header.m_Tempo;
	m_InitialSpeed = (uint8)Header.m_Speed;
	m_InitialGlobalVolume = 64;
	m_iRestartPosition = Header.m_RestartPosition;

	// Module info
	if (pModuleInfo)
	{
		pModuleInfo->m_Format = "FastTracker 2";
		pModuleInfo->m_Comment = "N/A";
		pModuleInfo->m_Name.SetLength(sizeof(Header.m_aSongName));
		pModuleInfo->m_TrackerName.SetLength(sizeof(Header.m_aTrackerName));

		FMemory::Copy(pModuleInfo->m_Name.GetPtr(), Header.m_aSongName, sizeof(Header.m_aSongName));
		FMemory::Copy(pModuleInfo->m_TrackerName.GetPtr(), Header.m_aTrackerName, sizeof(Header.m_aTrackerName));

		pModuleInfo->m_Name.Trim();
		pModuleInfo->m_TrackerName.Trim();
	}

	return true;
}
