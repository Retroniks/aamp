// ----------------------------------------------------------------
// File: mod_format_mtm.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#ifdef MODULE_MTM

#include <framework/base/memory/memory.h>
#include <framework/base/containers/array.h>
#include <framework/base/stream/stream.h>
#include <framework/base/containers/string.h>
#include <framework/audio/audiodrv.h>
#include "mod_protracker.h"
#include "mod_tables.h"
#include "mod.h"

// Structs
struct MTM_Header
{
	uint8	m_ID[3];			// MTM file marker
	uint8	m_Version;			// upper major, lower nibble minor version number
	char	m_SongName[21];		// ASCIIZ songname (20 bytes, 1 extra byte for termination)
	uint16	m_NumTracks;		// number of tracks saved
	uint8	m_LastPattern;		// last pattern number saved
	uint8	m_LastOrder;		// last order number to play (songlength-1)
	uint16	m_CommentSize;		// length of comment field
	uint8	m_NumSamples;		// number of samples saved
	uint8	m_Attribute;		// attribute byte (unused)
	uint8	m_BeatsPerTrack;
	uint8	m_NumChannels;		// number of channels used
	uint8	m_PanPositions[32];	// voice pan positions
};

struct MTM_Sample
{
	char	m_SampleName[23];
	uint32	m_Length;
	uint32	m_LoopStart;
	uint32	m_LoopEnd;
	uint8	m_FineTune;
	uint8	m_Volume;
	uint8	m_Attribute;
};

struct MTM_Track
{
	uint8	m_Data[64][3];
};

// ----------------------------------------------------------------
// Function:	MTM_LoadSample
// Description: N/A
// ----------------------------------------------------------------
static bool MTM_LoadSample(FInputStream& rStream, FMODSong::LInstrument& rInstrument, bool& rb16Bit)
{
	MTM_Sample s;
	FMemory::Zero(&s, sizeof(s));

	// All mtm-instruments has one sample
	rInstrument.AllocateSamples(1);

	FMODSong::LSample& rSample = rInstrument.GetSampleRef(0);

	// Read sample
	rStream.Read(s.m_SampleName, 22);
	rStream.ReadLE(s.m_Length);
	rStream.ReadLE(s.m_LoopStart);
	rStream.ReadLE(s.m_LoopEnd);
	rStream.ReadLE(s.m_FineTune);
	rStream.ReadLE(s.m_Volume);
	rStream.ReadLE(s.m_Attribute);

	if (s.m_Attribute & 1)
	{
		// Convert byte to samples
		s.m_Length >>= 1;
		s.m_LoopStart >>= 1;
		s.m_LoopEnd >>= 1;
		rb16Bit = true;
	}
	else
		rb16Bit = false;

	// Assign
	rSample.m_bValid		= true;
	rSample.m_nSamples		= s.m_Length;
	rSample.m_LoopStart		= s.m_LoopStart;
	rSample.m_LoopEnd		= s.m_LoopEnd;
	rSample.m_FineTune		= s.m_FineTune & 0xF;
	rSample.m_Volume		= s.m_Volume;
	rSample.m_Pan			= 128;
	rSample.m_pData			= nullptr;
	rSample.m_RelativeNote	= 0;

	if (s.m_LoopEnd - s.m_LoopStart > 2)
		rSample.m_PlayMode	= MOD_PLAYMODE_LOOP;
	else
		rSample.m_PlayMode	= MOD_PLAYMODE_NORMAL;

	return true;
}

// ----------------------------------------------------------------
// Function:	MTM_LoadPattern
// Description: N/A
// ----------------------------------------------------------------
static bool MTM_LoadPattern(FInputStream& rStream, FMODSong::LPattern& rPattern, const FFixedArray<MTM_Track>& Tracks, int NumChannels)
{
	rPattern.m_Length = 64;

	uint16 TrackSeqData[32];
	for (int j = 0; j < 32; j++)
		rStream.ReadLE(TrackSeqData[j]);

	FMODSong::LNote Note;
	FArray<FMODSong::LNote> Notes;

	for (int j = 0; j < 64; j++)
	{
		for (int k = 0; k < NumChannels; k++)
		{
			const uint8* b = Tracks[TrackSeqData[k]].m_Data[j];

			Note.m_Note			= (b[0] >> 2) - 1;
			Note.m_iInstrument	= (((b[0] & 3) << 4) | (b[1] >> 4)) - 1;
			Note.m_Effect		= b[1] & 0xF;
			Note.m_EffectParam	= b[2];
			Note.m_VolumeColumn	= 0;
			Note.m_Index		= j*NumChannels+k;

			if (Note.m_Note != -1)
				Note.m_Note++; // Why is this needed anyway...

			// Only add non-empty nodes
			if (!Note.IsEmpty())
				Notes.PushBack(Note);
		}
	}

	// Copy notes to pattern
	rPattern.Allocate(Notes.GetLength());

	for (int i = 0; i < Notes.GetLength(); i++)
		rPattern.m_pNotes[i] = Notes[i];

	return true;
}

// ----------------------------------------------------------------
// Function:	LoadMTM
// Description: N/A
// ----------------------------------------------------------------
bool FMODSong::LoadMTM(FInputStream& rStream, FMODInfo* pModuleInfo)
{
	CleanUp();

	if (rStream.IsReady() == false)
		return false;

	MTM_Header h;
	FMemory::Zero(&h, sizeof(h));

	// Read header
	rStream.Read(h.m_ID, 3);
	rStream.ReadLE(h.m_Version);
	rStream.Read(h.m_SongName, 20);
	rStream.ReadLE(h.m_NumTracks);
	rStream.ReadLE(h.m_LastPattern);
	rStream.ReadLE(h.m_LastOrder);
	rStream.ReadLE(h.m_CommentSize);
	rStream.ReadLE(h.m_NumSamples);
	rStream.ReadLE(h.m_Attribute);
	rStream.ReadLE(h.m_BeatsPerTrack);
	rStream.ReadLE(h.m_NumChannels);
	rStream.Read(h.m_PanPositions, 32);

	m_nOrders = h.m_LastOrder + 1;
	int NumPatterns = h.m_LastPattern + 1;

	if (h.m_NumChannels > MOD_MAX_TRACKS || h.m_NumSamples > MOD_MAX_INSTRUMENTS || m_nOrders > MOD_MAX_ORDERS || NumPatterns > MOD_MAX_PATTERNS)
		return false;

	// Read samples
	bool bSample16Bit[256] = { false };

	AllocateInstruments(h.m_NumSamples);

	for (int i = 0; i < m_nInstruments; i++)
	{
		if (!MTM_LoadSample(rStream, m_pInstruments[i], bSample16Bit[i]))
			return false;

		m_pInstruments[i].m_bValid = m_pInstruments[i].GetSampleRef(0).m_bValid;
	}

	// Read pattern orders
	uint8 Orders[128];
	rStream.Read(Orders, 128);

	for (int i = 0; i < m_nOrders; i++)
		m_PatternOrders[i] = Orders[i];

	// Tracks
	FFixedArray<MTM_Track> Tracks(h.m_NumTracks + 1);
	FMemory::Zero(&Tracks[0], sizeof(MTM_Track)); // Track 0 is the empty track

	for (int i = 1; i < Tracks.GetLength(); i++)
		for (int j = 0; j < 64; j++)
			rStream.Read(Tracks[i].m_Data[j], 3);

	// Load patterns
	AllocatePatterns(NumPatterns);

	for (int i = 0; i < NumPatterns; i++)
	{
		if (!MTM_LoadPattern(rStream, m_pPatterns[i], Tracks, h.m_NumChannels))
			return false;
	}

	// Read comment
	if (pModuleInfo)
	{
		pModuleInfo->m_Comment.SetLength(h.m_CommentSize);
		rStream.Read(pModuleInfo->m_Comment.GetPtr(), h.m_CommentSize);
	}
	else
		rStream.Seek(F_SEEK_CURRENT, h.m_CommentSize);

	// Load samples
	for (int i = 0; i < m_nInstruments; i++)
	{
		LSample& rSample = m_pInstruments[i].GetSampleRef(0);

		if (rSample.m_nSamples == 0)
			continue;

		rSample.AllocateData();

		// Read
		if (bSample16Bit[i])
		{
			// 16-bit
			uint16 Data;

			for (uint j = 0; j < rSample.m_nSamples; j++)
			{
				rStream.ReadLE(Data);
				rSample.m_pData[j] = Data - 0x8000;
			}
		}
		else
		{
			// 8-bit
			uint8 Data;

			for (uint j = 0; j < rSample.m_nSamples; j++)
			{
				rStream.Read(&Data, 1);
				rSample.m_pData[j] = (Data - 0x80) << 8;
			}
		}
	}

	// Set channel panning
	for (int i = 0; i < h.m_NumChannels; i++)
		m_InitialPan[i] = 255 * h.m_PanPositions[i] / 0xF;

	// Prepare
	m_nTracks = h.m_NumChannels;
	m_InitialBPM = 125;
	m_InitialSpeed = 6;
	m_InitialGlobalVolume = 64;
	m_Emulation = MOD_EMULATION_PT;
	m_iRestartPosition = 0;
	m_bReady = true;

	Prepare();

	// Module info
	if (pModuleInfo)
	{
		pModuleInfo->m_Format = "MultiTracker Module (MTM)";
		pModuleInfo->m_Name = h.m_SongName;
		pModuleInfo->m_TrackerName = "MultiTracker Module Editor";

		pModuleInfo->m_Name.Trim();
		pModuleInfo->m_Comment.Trim();
	}

	return true;
}

#endif
