// ----------------------------------------------------------------
// File: format_mtm.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#ifdef MODULE_MTM

#include <foo/base/string.h>
#include <foo/base/memory.h>
#include <foo/func/stream.h>
#include <framework/base/log.h>
#include <framework/func/string.h>
#include <framework/audio/audiokit.h>
#include "module.h"
#include "tables.h"
#include "protracker.h"

using namespace NFramework;

// MTM Format
class CMTMFormat : public CModuleFormat
{
public:
	bool	CanHandle(const NFoo::CMime &);
	bool	Load(NFoo::CInputStream &, CModule &, CModuleInfo *);

private:
	static NFoo::CMime ms_Mime;
};

NFoo::CMime CMTMFormat::ms_Mime("module/mtm");
MACRO_ADD_MIME_FILEEXT(mtm, "mtm", "module/mtm");
MACRO_REGISTER_CLASS(CMTMFormat, "moduleformat")

// Structs
struct MTMHeader
{
	uint8	aID[3];				// MTM file marker
	uint8	Version;			// upper major, lower nibble minor version number
	int8	aSongName[21];		// ASCIIZ songname (20 bytes, 1 extra byte for termination)
	uint16	NumTracks;			// number of tracks saved
	uint8	LastPattern;		// last pattern number saved
	uint8	LastOrder;			// last order number to play (songlength-1)
	uint16	CommentSize;		// length of comment field
	uint8	NumSamples;			// number of samples saved
	uint8	Attribute;			// attribute byte (unused)
	uint8	BeatsPerTrack;
	uint8	NumChannels;		// number of channels used
	uint8	aPanPositions[32];	// voice pan positions
};

struct MTMSample
{
	int8	aSampleName[23];
	uint32	Length;
	uint32	LoopStart;
	uint32	LoopEnd;
	uint8	FineTune;
	uint8	Volume;
	uint8	Attribute;
};

struct MTMTrack
{
	uint8	aByte[64][3];
};

// ----------------------------------------------------------------
// Name:		CanHandle
// Description: None
// ----------------------------------------------------------------
bool CMTMFormat::CanHandle(const NFoo::CMime &Mime)
{
	if (Mime == ms_Mime)
		return true;

	return false;
}

// ----------------------------------------------------------------
// Name:		Load
// Description: None
// ----------------------------------------------------------------
bool CMTMFormat::Load(NFoo::CInputStream &rStream, CModule &rModule, CModuleInfo *pModuleInfo)
{
	return rModule.LoadMTM(rStream, pModuleInfo);
}

// ----------------------------------------------------------------
// Name:		LoadSample
// Description: None
// ----------------------------------------------------------------
static bool LoadSample(NFoo::CInputStream &rStream, CModule::CInstrument &rInstrument, bool &rIs16Bit)
{
	MTMSample s;
	NFoo::MemorySet(&s, 0, sizeof s);

	// All mtm-instruments has one sample
	rInstrument.AllocateSamples(1);

	CModule::CSample &rSample = rInstrument.GetSampleRef(0);

	// Read sample
	rStream.Read(s.aSampleName, 22);
	rStream.ReadLE(s.Length);
	rStream.ReadLE(s.LoopStart);
	rStream.ReadLE(s.LoopEnd);
	rStream.ReadLE(s.FineTune);
	rStream.ReadLE(s.Volume);
	rStream.ReadLE(s.Attribute);

	if (s.Attribute & 1)
	{
		// Convert byte to samples
		s.Length >>= 1;
		s.LoopStart >>= 1;
		s.LoopEnd >>= 1;
		rIs16Bit = true;
	}
	else
		rIs16Bit = false;

	// Assign
	rSample.m_Valid			= true;
	rSample.m_NumSamples	= s.Length;
	rSample.m_LoopStart		= s.LoopStart;
	rSample.m_LoopEnd		= s.LoopEnd;
	rSample.m_FineTune		= s.FineTune & 0xF;
	rSample.m_Volume		= s.Volume;
	rSample.m_Pan			= 128;
	rSample.m_pData			= 0x0;
	rSample.m_RelativeNote	= 0;

	if (s.LoopEnd - s.LoopStart > 2)
		rSample.m_PlayMode	= CMixerVoice::PLAYMODE_LOOP;
	else
		rSample.m_PlayMode	= CMixerVoice::PLAYMODE_NORMAL;

	return true;
}

// ----------------------------------------------------------------
// Name:		LoadPattern
// Description: None
// ----------------------------------------------------------------
static bool LoadPattern(NFoo::CInputStream &rStream, CModule::CPattern &rPattern, const TStaticVector<MTMTrack>& Tracks, int NumChannels)
{
	rPattern.m_Length = 64;

	uint16 aTracks[32];
	for (int j = 0; j < 32; j++)
		rStream.ReadLE(aTracks[j]);

	CModule::CNote Note;
	TVector<CModule::CNote> Notes;

	for (int j = 0; j < 64; j++)
	{
		for (int k = 0; k < NumChannels; k++)
		{
			const uint8 *b = Tracks[aTracks[k]].aByte[j];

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
				Notes.InsertLast(Note);
		}
	}

	// Copy notes to pattern
	rPattern.Allocate(Notes.GetLength());

	for (int i = 0; i < Notes.GetLength(); i++)
		rPattern.m_pNotes[i] = Notes[i];

	return true;
}

// ----------------------------------------------------------------
// Name:		LoadMTM
// Description: None
// ----------------------------------------------------------------
bool CModule::LoadMTM(NFoo::CInputStream &rStream, CModuleInfo *pModuleInfo)
{
	CleanUp();

	if (rStream.IsReady() == false)
		return false;

	MTMHeader h;
	NFoo::MemorySet(&h, 0, sizeof h);

	// Read header
	rStream.Read(h.aID, 3);
	rStream.ReadLE(h.Version);
	rStream.Read(h.aSongName, 20);
	rStream.ReadLE(h.NumTracks);
	rStream.ReadLE(h.LastPattern);
	rStream.ReadLE(h.LastOrder);
	rStream.ReadLE(h.CommentSize);
	rStream.ReadLE(h.NumSamples);
	rStream.ReadLE(h.Attribute);
	rStream.ReadLE(h.BeatsPerTrack);
	rStream.ReadLE(h.NumChannels);
	rStream.Read(h.aPanPositions, 32);

	m_NumOrders = h.LastOrder + 1;
	int NumPatterns = h.LastPattern + 1;

	if (h.NumChannels > MAX_TRACKS || h.NumSamples > MAX_INSTRUMENTS || m_NumOrders > MAX_ORDERS || NumPatterns > MAX_PATTERNS)
		return false;

	// Read samples
	bool aSample16Bit[256] = { false };

	AllocateInstruments(h.NumSamples);

	for (int i = 0; i < m_NumInstruments; i++)
	{
		if (!LoadSample(rStream, m_pInstruments[i], aSample16Bit[i]))
			return false;

		m_pInstruments[i].m_Valid = m_pInstruments[i].GetSampleRef(0).m_Valid;
	}

	// Read pattern orders
	uint8 Orders[128];
	rStream.Read(Orders, 128);

	for (int i = 0; i < m_NumOrders; i++)
		m_PatternOrders[i] = Orders[i];

	// Tracks
	TStaticVector<MTMTrack> Tracks(h.NumTracks + 1);
	NFoo::MemorySet(&Tracks[0], 0, sizeof (MTMTrack)); // Track 0 is the empty track

	for (int i = 1; i < Tracks.GetLength(); i++)
		for (int j = 0; j < 64; j++)
			rStream.Read(Tracks[i].aByte[j], 3);

	// Load patterns
	AllocatePatterns(NumPatterns);

	for (int i = 0; i < NumPatterns; i++)
	{
		if (!LoadPattern(rStream, m_pPatterns[i], Tracks, h.NumChannels))
			return false;
	}

	// Read comment
	if (pModuleInfo)
	{
		pModuleInfo->m_Comment.SetLength(h.CommentSize);
		rStream.Read(pModuleInfo->m_Comment.GetPointer(), h.CommentSize);
	}
	else
		rStream.Seek(h.CommentSize, NFoo::CInputStream::ESeekCurrent);

	// Load samples
	for (int i = 0; i < m_NumInstruments; i++)
	{
		CSample &rSample = m_pInstruments[i].GetSampleRef(0);

		if (rSample.m_NumSamples == 0)
			continue;

		rSample.AllocateData();

        // Read
		if (aSample16Bit[i])
		{
			// 16-bit
			uint16 Data;

			for (int i = 0; i < rSample.m_NumSamples; i++)
			{
				rStream.ReadLE(Data);
				rSample.m_pData[i] = Data - 0x8000;
			}
		}
		else
		{
			// 8-bit
			uint8 Data;

			for (int j = 0; j < rSample.m_NumSamples; j++)
			{
				rStream.Read(&Data, 1);
				rSample.m_pData[j] = (Data - 0x80) << 8;
			}
		}
	}

	// Set channel panning
	for (int i = 0; i < h.NumChannels; i++)
		m_InitialPan[i] = 255 * h.aPanPositions[i] / 0xF;

	// Prepare
	Prepare();

	m_NumTracks = h.NumChannels;
	m_InitialBPM = 125;
	m_InitialSpeed = 6;
	m_InitialGlobalVolume = 64;
	m_PlayerEmulation = EMULATION_PT;
	m_RestartPosition = 0;
	m_Ready = true;

	// Module info
	if (pModuleInfo)
	{
		pModuleInfo->m_pFormat = "MultiTracker Module (MTM)";
		pModuleInfo->m_Name = h.aSongName;
		pModuleInfo->m_TrackerName = "MultiTracker Module Editor";

		pModuleInfo->m_Name.Trim();
		pModuleInfo->m_Comment.Trim();
	}

	return true;
}

#endif
