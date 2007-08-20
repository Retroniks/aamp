// ----------------------------------------------------------------
// File: format_xm.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#ifdef MODULE_XM

#include <foo/base/string.h>
#include <foo/func/stream.h>
#include <framework/base/log.h>
#include <framework/math/math.h>
#include <framework/audio/audiokit.h>
#include "module.h"
#include "tables.h"
#include "fasttracker2.h"

using namespace NFramework;

// XM Format
class CXMFormat : public CModuleFormat
{
public:
	bool	CanHandle(const NFoo::CMime &);
	bool	Load(NFoo::CInputStream &, CModule &, CModuleInfo *pModuleInfo);

private:
	static NFoo::CMime ms_Mime;
};

NFoo::CMime CXMFormat::ms_Mime("module/xm");
MACRO_ADD_MIME_FILEEXT(xm, "xm", "module/xm");
MACRO_REGISTER_CLASS(CXMFormat, "moduleformat")

// Structs
struct XMSample
{
	uint32	DataLength;
	int32	LoopStart;
	int32	LoopLength;
	uint8	Volume;
	int8	FineTune;
	uint8	Flags;
	uint8	Pan;
	uint8	RelativeNote;
};

struct EnvelopePoint
{
	uint16	x, y;
};

// ----------------------------------------------------------------
// Name:		CanHandle
// Description: None
// ----------------------------------------------------------------
bool CXMFormat::CanHandle(const NFoo::CMime &Mime)
{
	if (Mime == ms_Mime)
		return true;

	return false;
}

// ----------------------------------------------------------------
// Name:		Load
// Description: None
// ----------------------------------------------------------------
bool CXMFormat::Load(NFoo::CInputStream &rStream, CModule &rModule, CModuleInfo *pModuleInfo)
{
	return rModule.LoadXM(rStream, pModuleInfo);
}

// ----------------------------------------------------------------
// Name:		ConvertDPCMToPCM
// Description: None
// ----------------------------------------------------------------
static void ConvertDPCMToPCM(CModule::CSample &rSample)
{
	int16 PCM = 0;

	for (int i = 0; i < rSample.m_DataLength; i++)
	{
		PCM += rSample.m_pData[i];
		rSample.m_pData[i] = PCM;
	}
}

// ----------------------------------------------------------------
// Name:		ComputeEnvelopeTable
// Description: None
// ----------------------------------------------------------------
static void ComputeEnvelopeTable(int NumPoints, EnvelopePoint aPoints[12], uint16 &rTableSize, uint8 *&pTable)
{
	int Size = -1;

	// Find x max
	for (int i = 0; i < NumPoints; i++)
	{
		if (aPoints[i].x > Size)
			Size = aPoints[i].x;
	}

	++Size;

	pTable = new uint8 [Size];
	rTableSize = Size;

	// Linear interpolate y
	int Point0 = -1, Point1, DeltaX;

	for (int i = 0; i < Size; i++)
	{
		Point1 = Min(Point0 + 1, NumPoints - 1);

		if (i >= aPoints[Point1].x)
		{
			if (++Point0 == NumPoints - 1)
			{
				pTable[i] = aPoints[Point0].y;
				break;
			}

			Point1 = Point0 + 1;
			DeltaX = aPoints[Point1].x - aPoints[Point0].x;

			if (DeltaX == 0)
				continue;
		}

		int y0 = aPoints[Point0].y;
		int y1 = aPoints[Point1].y;

		pTable[i] = y0 + (y1-y0) * (i-aPoints[Point0].x) / DeltaX;
	}
}

// ----------------------------------------------------------------
// Name:		LoadPattern
// Description: None
// ----------------------------------------------------------------
static bool LoadPattern(NFoo::CInputStream &rStream, CModule::CPattern &rPattern, int NumChannels)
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

		CModule::CNote Note;
		TVector<CModule::CNote> Notes;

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
				NoteNumber = NOTE_KEYOFF;

			if (Instrument >= 0x80)
			{
				CLog::Write("DEBUG: bad instrument number\n");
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
				Notes.InsertLast(Note);
		}

		// Copy notes to pattern
		rPattern.Allocate(Notes.GetLength());

		for (int i = 0; i < Notes.GetLength(); i++)
			rPattern.m_pNotes[i] = Notes[i];
	}

	return true;
}

// ----------------------------------------------------------------
// Name:		LoadInstrument
// Description: None
// ----------------------------------------------------------------
static bool LoadInstrument(NFoo::CInputStream &rStream, CModule::CInstrument &rInstrument)
{
	uint32	InstrumentSize;
	int8	InstrumentName[22] = { 0 };
	int16	NumSamples = 0;

	uint32 StreamSampleOffset = rStream.GetPosition();

	rStream.ReadLE(InstrumentSize);
	rStream.Read(InstrumentName, 22);
	rStream.Seek(1, NFoo::CInputStream::ESeekCurrent);
	rStream.ReadLE(NumSamples);

	if (NumSamples > MAX_SAMPLES)
		return false;

	StreamSampleOffset += InstrumentSize;

	if (NumSamples > 0)
	{
		uint32 SampleHeaderSize;
		uint8  NumVolEnvelopePoints, NumPanEnvelopePoints;
		EnvelopePoint VolEnvelopePoints[12], PanEnvelopePoints[12];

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
		rInstrument.m_Valid				= true;

		// Valid instrument?
		for (int i = 0; i < 96; i++)
		{
			if (rInstrument.m_SampleTable[i] >= NumSamples)
			{
				rInstrument.m_Valid = false;
				break;
			}
		}

		if (rInstrument.m_VibType > 3)
		{
			CLog::Write("DEBUG: invalid instrument vibrato type\n");
			rInstrument.m_VibType = 0;
		}

		// Volume envelope
		if ((rInstrument.m_VolEnvelopeFlags & ENVELOPE_ON) && NumVolEnvelopePoints >= 2)
		{
			if (NumVolEnvelopePoints > 12)
			{
				CLog::Write("Invalid .xm-file: Too many envelope points\n");
				//return false;
			}

			ComputeEnvelopeTable(NumVolEnvelopePoints, VolEnvelopePoints, rInstrument.m_VolEnvelopeTableSize, rInstrument.m_pVolEnvelopeTable);

			rInstrument.m_VolSustainPoint = VolEnvelopePoints[rInstrument.m_VolSustainPoint].x;
			rInstrument.m_VolLoopStart = VolEnvelopePoints[rInstrument.m_VolLoopStart].x;
			rInstrument.m_VolLoopEnd = VolEnvelopePoints[rInstrument.m_VolLoopEnd].x;
		}
		else
			rInstrument.m_VolEnvelopeFlags = 0;

		// Panning envelope
		if ((rInstrument.m_PanEnvelopeFlags & ENVELOPE_ON) && NumPanEnvelopePoints >= 2)
		{
			if (NumPanEnvelopePoints > 12)
			{
				CLog::Write("Invalid .xm-file: Too many envelope points\n");
				//return false;
			}

			ComputeEnvelopeTable(NumPanEnvelopePoints, PanEnvelopePoints, rInstrument.m_PanEnvelopeTableSize, rInstrument.m_pPanEnvelopeTable);

			rInstrument.m_PanSustainPoint = PanEnvelopePoints[rInstrument.m_PanSustainPoint].x;
			rInstrument.m_PanLoopStart = PanEnvelopePoints[rInstrument.m_PanLoopStart].x;
			rInstrument.m_PanLoopEnd = PanEnvelopePoints[rInstrument.m_PanLoopEnd].x;
		}
		else
			rInstrument.m_PanEnvelopeFlags = 0;

		// Load samples
		TStaticVector<XMSample> XMSamples(NumSamples);

		// Seek to sample data
		rStream.Seek(StreamSampleOffset);

		// Allocate samples
		rInstrument.AllocateSamples(NumSamples);

		for (int j = 0; j < NumSamples; j++)
		{
			// Read sample
			rStream.ReadLE(XMSamples[j].DataLength);
			rStream.ReadLE(XMSamples[j].LoopStart);
			rStream.ReadLE(XMSamples[j].LoopLength);
			rStream.ReadLE(XMSamples[j].Volume);
			rStream.ReadLE(XMSamples[j].FineTune);
			rStream.ReadLE(XMSamples[j].Flags);
			rStream.ReadLE(XMSamples[j].Pan);
			rStream.ReadLE(XMSamples[j].RelativeNote);
			rStream.Seek(23, NFoo::CInputStream::ESeekCurrent);

			CModule::CSample &rSample = rInstrument.GetSampleRef(j);

			if (XMSamples[j].DataLength > 0)
			{
				rSample.m_Valid		= true;
				rSample.m_LoopStart	= XMSamples[j].LoopStart;
				rSample.m_LoopEnd		= XMSamples[j].LoopStart + XMSamples[j].LoopLength;
				rSample.m_FineTune		= XMSamples[j].FineTune;
				rSample.m_Volume		= XMSamples[j].Volume;
				rSample.m_Pan			= XMSamples[j].Pan;
				rSample.m_RelativeNote = XMSamples[j].RelativeNote;

				// Looping
				if (XMSamples[j].Flags & 1)
					rSample.m_PlayMode = CMixerVoice::PLAYMODE_LOOP;
				else if (XMSamples[j].Flags & 2)
					rSample.m_PlayMode = CMixerVoice::PLAYMODE_PINGPONG;
				else
					rSample.m_PlayMode = CMixerVoice::PLAYMODE_NORMAL;
			}
			else
				rSample.m_Valid = false;
		}

		// Sample data
		for (int j = 0; j < NumSamples; j++)
		{
			if (XMSamples[j].DataLength > 0)
			{
				int Bits = XMSamples[j].Flags & 16 ? 16 : 8;

				CModule::CSample &rSample = rInstrument.GetSampleRef(j);

				if (Bits == 8)
				{
					// 8-bit sample data
					rSample.m_DataLength = XMSamples[j].DataLength;
					rSample.AllocateData();

					for (int i = 0; i < rSample.m_DataLength; i++)
						rSample.m_pData[i] = rStream.ReadLE<int8>() << 8;
				}
				else
				{
					// 16-bit sample data
					rSample.m_DataLength = XMSamples[j].DataLength >> 1;
					rSample.AllocateData();

					for (int i = 0; i < rSample.m_DataLength; i++)
						rSample.m_pData[i] = rStream.ReadLE<int16>();

					// Fix loop points in 16 bit
					rSample.m_LoopStart >>= 1;
					rSample.m_LoopEnd >>= 1;
				}

				// Convert to PCM data
				ConvertDPCMToPCM(rSample);
			}
		}
	}
	else
	{
		rInstrument.m_Valid = false;
		rStream.Seek(StreamSampleOffset);
	}

	return true;
}

// ----------------------------------------------------------------
// Name:		LoadXM
// Description: None
// ----------------------------------------------------------------
bool CModule::LoadXM(NFoo::CInputStream &rStream, CModuleInfo *pModuleInfo)
{
	CleanUp();

	if (rStream.IsReady() == false)
		return false;

	int8	ID[18]			= { 0 };
	int8	SongName[21]	= { 0 };
	int8	TrackerName[21] = { 0 };
	uint8	Dummy1A;
	uint16	Version;

	// ID text
	rStream.Read(ID, 17);

	if (NFoo::StringCompare(ID, "Extended Module: ", 17))
		return false;

	rStream.Read(SongName, 20);
	rStream.ReadLE(Dummy1A);
	rStream.Read(TrackerName, 20);
	rStream.ReadLE(Version);

	if (Dummy1A != 0x1A)
		return false;

	if (Version != 0x0104)
	{
		CLog::Write("DEBUG: old unsupported xm format (0x%X)\n", Version);
		return false;
	}

	// Header
	rStream.Seek(60);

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

	if (NumChannels > MAX_TRACKS || NumInstruments > MAX_INSTRUMENTS ||
		NumPatterns > MAX_PATTERNS || SongLength > MAX_ORDERS)
		return false;

	// Read pattern orders
	uint8 Orders[256];
	rStream.Read(Orders, 256);

	m_NumOrders = SongLength;

	for (int i = 0; i < SongLength; i++)
		m_PatternOrders[i] = Orders[i];

	// Also count empty patterns
	int NumRealPatterns = 0;

	for (int i = 0; i < SongLength; i++)
	{
		if (m_PatternOrders[i] + 1 > NumRealPatterns)
			NumRealPatterns = m_PatternOrders[i] + 1;
	}

	if (NumRealPatterns > MAX_PATTERNS)
		return false;

	// Read pattern data
	rStream.Seek(60 + MainHeaderSize);

	AllocatePatterns( Max(NumPatterns, NumRealPatterns) );

	for (int i = 0; i < NumPatterns; i++)
	{
		if (!LoadPattern(rStream, m_pPatterns[i], NumChannels))
			return false;
	}

	for (int i = NumPatterns; i < NumRealPatterns; i++)
		m_pPatterns[i].m_Length = 64; // Default length

	// Read instruments
	AllocateInstruments(NumInstruments);

	for (int i = 0; i < NumInstruments; i++)
		if (!LoadInstrument(rStream, m_pInstruments[i]))
			return false;

	// Initialize
	Prepare();

	m_NumTracks = NumChannels;
	m_InitialBPM = BPM;
	m_InitialSpeed = Speed;
	m_InitialGlobalVolume = 64;
	m_PlayerEmulation = EMULATION_FT2;
	m_RestartPosition = RestartPosition;
	m_Flags = FLAG_RESET_PAN;
	m_Ready = true;

	if (Flags & 1)
		m_FormatFlags = CFastTracker2Track::FLAG_PERIOD_SCALE_LINEAR;
	else
		m_FormatFlags = CFastTracker2Track::FLAG_PERIOD_SCALE_AMIGA;

	// Module info
	if (pModuleInfo)
	{
		pModuleInfo->m_pFormat = "FastTracker 2";
		pModuleInfo->m_Name = SongName;
		pModuleInfo->m_TrackerName = TrackerName;
		pModuleInfo->m_Comment = "N/A";

		pModuleInfo->m_Name.Trim();
		pModuleInfo->m_TrackerName.Trim();
	}

	return true;
}

#endif
