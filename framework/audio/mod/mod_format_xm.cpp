// ----------------------------------------------------------------
// File: mod_format_xm.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#ifdef MODULE_XM

#include <framework/base/io/stream.h>
#include <framework/audio/audiodrv.h>
#include "mod_fasttracker2.h"
#include "mod_tables.h"
#include "mod.h"

struct XM_Sample
{
	uint32	m_DataLength;
	int32	m_LoopStart;
	int32	m_LoopLength;
	uint8	m_Volume;
	int8	m_FineTune;
	uint8	m_Flags;
	uint8	m_Pan;
	uint8	m_RelativeNote;
};

struct XM_EnvelopePoint
{
	uint16	x;
	uint16	y;
};

// ----------------------------------------------------------------
// Function:	XM_DecompressSample
// Description: N/A
// ----------------------------------------------------------------
static void XM_DecompressSample(FMODSong::LSample& rSample)
{
	int16 PCM = 0;

	for (uint32 i = 0; i < rSample.m_nSamples; i++)
	{
		PCM += rSample.m_pData[i];
		rSample.m_pData[i] = PCM;
	}
}

// ----------------------------------------------------------------
// Function:	XM_ComputeEnvelopeTable
// Description: N/A
// ----------------------------------------------------------------
static bool XM_ComputeEnvelopeTable(int nPoints, XM_EnvelopePoint pPoints[12], uint16& rTableSize, uint8 *&pTable)
{
	F_ASSERT(nPoints > 1);

	if (nPoints > 12)
	{
		FTraceMessageDebugOnly("XM: Too many envelope points\n");
		return false;
	}

	// Sometimes the first point is at x = 1. I don't know how that could be how that could happen but we snap it to 0
	pPoints[0].x = 0;

	// Validate: Some XM files have points with non-sense data but still plays well in FT2. We ignore these instruments
	for (int i = 0; i < nPoints - 1; i++)
	{
		if (pPoints[i + 1].x <= pPoints[i].x)
		{
			FTraceMessageDebugOnly("XM: Invalid envelope point, skipping\n");

			// 'i' was the last valid point
			nPoints = i + 1;
			if (nPoints < 2)
				return false;

			break;
		}
	}

	// Allocate table
	rTableSize = pPoints[nPoints - 1].x + 1;
	pTable = FNew uint8 [rTableSize];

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

		int dx = pPoints[iPoint1].x - pPoints[iPoint0].x;
		int y0 = pPoints[iPoint0].y;
		int y1 = pPoints[iPoint1].y;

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
static bool XM_LoadPattern(FInputStream& rStream, FMODSong::LPattern& rPattern, int NumChannels)
{
	uint32 PatternHeaderSize;
	uint8  PatternPackingType;
	uint16 PatternLength;
	uint16 PatternDataSize;

	rStream.ReadLE(PatternHeaderSize);
	rStream.ReadLE(PatternPackingType);
	rStream.ReadLE(PatternLength);
	rStream.ReadLE(PatternDataSize);

	if (PatternLength > 256)
		return false;

	rPattern.m_Length = PatternLength;

	if (PatternDataSize > 0)
	{
		int NumNotes = PatternLength * NumChannels;

		FMODSong::LNote Note;
		FArray<FMODSong::LNote> Notes;

		for (int j = 0; j < NumNotes; j++)
		{
			uint8 Data;

			int NoteNumber			= -1;
			int Instrument			= -1;
			int VolumeColumn		= 0;
			int Effect				= 0;
			int EffectParam 		= 0;

			rStream.ReadLE(Data);

			if (Data & 0x80)
			{
				if (Data & 1)
					NoteNumber		= rStream.ReadLE<uint8>() - 1;
				if (Data & 2)
					Instrument		= rStream.ReadLE<uint8>() - 1;
				if (Data & 4)
					VolumeColumn	= rStream.ReadLE<uint8>();
				if (Data & 8)
					Effect			= rStream.ReadLE<uint8>();
				if (Data & 16)
					EffectParam		= rStream.ReadLE<uint8>();
			}
			else
			{
				NoteNumber			= Data - 1;
				Instrument			= rStream.ReadLE<uint8>() - 1;
				VolumeColumn		= rStream.ReadLE<uint8>();
				Effect				= rStream.ReadLE<uint8>();
				EffectParam			= rStream.ReadLE<uint8>();
			}

			// Key Off
			if (NoteNumber == 96)
				NoteNumber = MOD_NOTE_KEYOFF;

			if (Instrument >= 0x80)
			{
				FTraceMessageDebugOnly("XM: Bad instrument number\n");
				Instrument = -1;
			}

			Note.m_Note			= NoteNumber;
			Note.m_iInstrument 	= Instrument;
			Note.m_Effect		= Effect;
			Note.m_EffectParam	= EffectParam;
			Note.m_VolumeColumn	= VolumeColumn;
			Note.m_Index		= j;

			// Only add non-empty nodes
			if (!Note.IsEmpty())
				Notes.PushBack(Note);
		}

		// Copy notes to pattern
		rPattern.Allocate(Notes.GetLength());

		for (int i = 0; i < Notes.GetLength(); i++)
			rPattern.m_pNotes[i] = Notes[i];
	}

	return true;
}

// ----------------------------------------------------------------
// Function:	XM_LoadInstrument
// Description: N/A
// ----------------------------------------------------------------
static bool XM_LoadInstrument(FInputStream& rStream, FMODSong::LInstrument& rInstrument)
{
	uint32	InstrumentSize;
	int8	InstrumentName[22] = { 0 };
	int16	NumSamples = 0;

	fint StreamSampleOffset = rStream.GetPosition();

	rStream.ReadLE(InstrumentSize);
	rStream.Read(InstrumentName, 22);
	rStream.Seek(F_SEEK_CURRENT, 1);
	rStream.ReadLE(NumSamples);

	if (NumSamples > MOD_MAX_SAMPLES)
	{
		FTraceMessageDebugOnly("XM: Instrument have too many samples\n");
		return false;
	}

	StreamSampleOffset += InstrumentSize;

	if (NumSamples > 0)
	{
		uint32 SampleHeaderSize;
		uint8  NumVolEnvelopePoints, NumPanEnvelopePoints;
		XM_EnvelopePoint VolEnvelopePoints[12], PanEnvelopePoints[12];

		rStream.ReadLE(SampleHeaderSize);
		rStream.Read(rInstrument.m_SampleTable, 96);
		rStream.Read(VolEnvelopePoints, 48);
		rStream.Read(PanEnvelopePoints, 48);
		rStream.ReadLE(NumVolEnvelopePoints);
		rStream.ReadLE(NumPanEnvelopePoints);

		rInstrument.m_VolSustainPoint 	= rStream.ReadLE<uint8>();
		rInstrument.m_VolLoopStart 		= rStream.ReadLE<uint8>();
		rInstrument.m_VolLoopEnd 		= rStream.ReadLE<uint8>();
		rInstrument.m_PanSustainPoint 	= rStream.ReadLE<uint8>();
		rInstrument.m_PanLoopStart		= rStream.ReadLE<uint8>();
		rInstrument.m_PanLoopEnd		= rStream.ReadLE<uint8>();
		rInstrument.m_VolEnvelopeFlags	= rStream.ReadLE<uint8>();
		rInstrument.m_PanEnvelopeFlags	= rStream.ReadLE<uint8>();
		rInstrument.m_VibType			= rStream.ReadLE<uint8>();
		rInstrument.m_VibSweep			= rStream.ReadLE<uint8>();
		rInstrument.m_VibDepth			= rStream.ReadLE<uint8>();
		rInstrument.m_VibRate			= rStream.ReadLE<uint8>();
		rInstrument.m_FadeOut			= rStream.ReadLE<uint16>();
		rInstrument.m_bValid			= true;

		// Valid instrument?
		for (int i = 0; i < 96; i++)
		{
			if (rInstrument.m_SampleTable[i] >= NumSamples)
			{
				rInstrument.m_bValid = false;
				break;
			}
		}

		if (rInstrument.m_VibType > 3)
		{
			FTraceMessageDebugOnly("XM: Invalid instrument vibrato type\n");
			rInstrument.m_VibType = 0;
		}

		// m_Volume envelope
		if ((rInstrument.m_VolEnvelopeFlags & MOD_ENVELOPE_ON) && NumVolEnvelopePoints >= 2)
		{
			if (!XM_ComputeEnvelopeTable(NumVolEnvelopePoints, VolEnvelopePoints, rInstrument.m_VolEnvelopeTableSize, rInstrument.m_pVolEnvelopeTable))
				rInstrument.m_bValid = false;

			rInstrument.m_VolSustainPoint = VolEnvelopePoints[rInstrument.m_VolSustainPoint].x;
			rInstrument.m_VolLoopStart = VolEnvelopePoints[rInstrument.m_VolLoopStart].x;
			rInstrument.m_VolLoopEnd = VolEnvelopePoints[rInstrument.m_VolLoopEnd].x;
		}
		else
			rInstrument.m_VolEnvelopeFlags = 0;

		// Panning envelope
		if ((rInstrument.m_PanEnvelopeFlags & MOD_ENVELOPE_ON) && NumPanEnvelopePoints >= 2)
		{
			if (!XM_ComputeEnvelopeTable(NumPanEnvelopePoints, PanEnvelopePoints, rInstrument.m_PanEnvelopeTableSize, rInstrument.m_pPanEnvelopeTable))
				rInstrument.m_bValid = false;

			rInstrument.m_PanSustainPoint = PanEnvelopePoints[rInstrument.m_PanSustainPoint].x;
			rInstrument.m_PanLoopStart = PanEnvelopePoints[rInstrument.m_PanLoopStart].x;
			rInstrument.m_PanLoopEnd = PanEnvelopePoints[rInstrument.m_PanLoopEnd].x;
		}
		else
			rInstrument.m_PanEnvelopeFlags = 0;

		// Load samples
		XM_Sample* pXMSamples = FNew XM_Sample [NumSamples];

		// Seek to sample data
		rStream.Seek(F_SEEK_BEGIN, StreamSampleOffset);

		// Allocate samples
		rInstrument.AllocateSamples(NumSamples);

		for (int j = 0; j < NumSamples; j++)
		{
			// Read sample
			rStream.ReadLE(pXMSamples[j].m_DataLength);
			rStream.ReadLE(pXMSamples[j].m_LoopStart);
			rStream.ReadLE(pXMSamples[j].m_LoopLength);
			rStream.ReadLE(pXMSamples[j].m_Volume);
			rStream.ReadLE(pXMSamples[j].m_FineTune);
			rStream.ReadLE(pXMSamples[j].m_Flags);
			rStream.ReadLE(pXMSamples[j].m_Pan);
			rStream.ReadLE(pXMSamples[j].m_RelativeNote);
			rStream.Seek(F_SEEK_CURRENT, 23);

			FMODSong::LSample& rSample = rInstrument.GetSampleRef(j);

			if (pXMSamples[j].m_DataLength > 0)
			{
				rSample.m_bValid		= true;
				rSample.m_LoopStart		= pXMSamples[j].m_LoopStart;
				rSample.m_LoopEnd		= pXMSamples[j].m_LoopStart + pXMSamples[j].m_LoopLength;
				rSample.m_FineTune		= pXMSamples[j].m_FineTune;
				rSample.m_Volume		= pXMSamples[j].m_Volume;
				rSample.m_Pan			= pXMSamples[j].m_Pan;
				rSample.m_RelativeNote	= pXMSamples[j].m_RelativeNote;

				// Looping
				if (pXMSamples[j].m_Flags & 1)
					rSample.m_PlayMode = MOD_PLAYMODE_LOOP;
				else if (pXMSamples[j].m_Flags & 2)
					rSample.m_PlayMode = MOD_PLAYMODE_PINGPONG;
				else
					rSample.m_PlayMode = MOD_PLAYMODE_NORMAL;
			}
			else
				rSample.m_bValid = false;
		}

		// Sample data
		for (int j = 0; j < NumSamples; j++)
		{
			if (pXMSamples[j].m_DataLength > 0)
			{
				int Bits = pXMSamples[j].m_Flags & 16 ? 16 : 8;

				FMODSong::LSample& rSample = rInstrument.GetSampleRef(j);

				if (Bits == 8)
				{
					// 8-bit sample data
					rSample.m_nSamples = pXMSamples[j].m_DataLength;
					rSample.AllocateData();

					const int nRead = (int)rStream.Read(rSample.m_pData, rSample.m_nSamples);
					FMemZero(rSample.m_pData + nRead, rSample.m_nSamples - nRead);

					// Convert to int16
					for (uint i = rSample.m_nSamples; i--;)
						rSample.m_pData[i] = ((int8*)rSample.m_pData)[i] << 8;
				}
				else
				{
					// 16-bit sample data
					rSample.m_nSamples = pXMSamples[j].m_DataLength >> 1;
					rSample.AllocateData();

					const int nRead = (int)rStream.Read(rSample.m_pData, 2 * rSample.m_nSamples);
					FMemZero(rSample.m_pData + nRead, 2 * rSample.m_nSamples - nRead);

					// Byte swap
					for (uint32 i = 0; i < rSample.m_nSamples; i++)
						FByteSwapLEtoCPU(rSample.m_pData[i]);

					// Fix loop points in 16 bit
					rSample.m_LoopStart >>= 1;
					rSample.m_LoopEnd >>= 1;
				}

				// Convert to PCM data
				XM_DecompressSample(rSample);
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
bool FMODSong::LoadXM(FInputStream& rStream, FMODInfo* pModuleInfo)
{
	CleanUp();

	if (rStream.IsReady() == false)
		return false;

	char	ID[18]			= { 0 };
	char	SongName[21]	= { 0 };
	char	TrackerName[21] = { 0 };
	uint8	Dummy1A;
	uint16	Version;

	// ID text
	rStream.Read(ID, 17);

	if (FStringTools::Compare(ID, "Extended Module: ", 17))
		return false;

	rStream.Read(SongName, 20);
	rStream.ReadLE(Dummy1A);
	rStream.Read(TrackerName, 20);
	rStream.ReadLE(Version);

	if (Dummy1A != 0x1A)
		return false;

	if (Version != 0x0104)
	{
		FTraceMessageDebugOnly("XM: Old unsupported xm format (0x%X)\n", Version);
		return false;
	}

	// Header
	rStream.Seek(F_SEEK_BEGIN, 60);

	uint32 MainHeaderSize;
	uint16 SongLength, RestartPosition;
	uint16 NumChannels, NumPatterns, NumInstruments;
	uint16 Flags, Speed, BPM;

	rStream.ReadLE(MainHeaderSize);
	rStream.ReadLE(SongLength);
	rStream.ReadLE(RestartPosition);
	rStream.ReadLE(NumChannels);
	rStream.ReadLE(NumPatterns);
	rStream.ReadLE(NumInstruments);
	rStream.ReadLE(Flags);
	rStream.ReadLE(Speed);
	rStream.ReadLE(BPM);

	if (NumChannels > MOD_MAX_TRACKS || NumInstruments > MOD_MAX_INSTRUMENTS ||
	        NumPatterns > MOD_MAX_PATTERNS || SongLength > MOD_MAX_ORDERS)
		return false;

	// Read pattern orders
	uint8 Orders[256];
	rStream.Read(Orders, 256);

	m_nOrders = SongLength;

	for (int i = 0; i < SongLength; i++)
		m_PatternOrders[i] = Orders[i];

	// Also count empty patterns
	int NumRealPatterns = 0;

	for (int i = 0; i < SongLength; i++)
	{
		if (m_PatternOrders[i] + 1 > NumRealPatterns)
			NumRealPatterns = m_PatternOrders[i] + 1;
	}

	if (NumRealPatterns > MOD_MAX_PATTERNS)
		return false;

	// Read pattern data
	rStream.Seek(F_SEEK_BEGIN, 60 + MainHeaderSize);

	AllocatePatterns( FMax(NumPatterns, NumRealPatterns) );

	for (int i = 0; i < NumPatterns; i++)
	{
		if (!XM_LoadPattern(rStream, m_pPatterns[i], NumChannels))
			return false;
	}

	for (int i = NumPatterns; i < NumRealPatterns; i++)
		m_pPatterns[i].m_Length = 64; // Default length

	// Read instruments
	AllocateInstruments(NumInstruments);

	for (int i = 0; i < NumInstruments; i++)
	{
		if (!XM_LoadInstrument(rStream, m_pInstruments[i]))
			return false;
	}

	// Pan positions (not really used)
	for (int i = 0; i < MOD_MAX_TRACKS; i++)
		m_InitialPan[i] = 128;

	// Initialize
	m_nTracks = (uint8)NumChannels;
	m_InitialBPM = (uint8)BPM;
	m_InitialSpeed = (uint8)Speed;
	m_InitialGlobalVolume = 64;
	m_Emulation = MOD_EMULATION_FT2;
	m_iRestartPosition = RestartPosition;
	m_bReady = true;

	if (Flags & 1)
		m_FormatFlags = FMODTrack_FastTracker2::FLAG_PERIOD_SCALE_LINEAR;
	else
		m_FormatFlags = FMODTrack_FastTracker2::FLAG_PERIOD_SCALE_AMIGA;

	Prepare();

	// Module info
	if (pModuleInfo)
	{
		pModuleInfo->m_Format = "FastTracker 2";
		pModuleInfo->m_Name = SongName;
		pModuleInfo->m_TrackerName = TrackerName;
		pModuleInfo->m_Comment = "N/A";

		pModuleInfo->m_Name.Trim();
		pModuleInfo->m_TrackerName.Trim();
	}

	return true;
}

#endif
