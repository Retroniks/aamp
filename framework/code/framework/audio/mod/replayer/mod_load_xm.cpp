// ----------------------------------------------------------------
// File: mod_load_xm.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <framework/base/cpu/numericlimits.h>
#include <framework/base/io/stream.h>
#include <framework/base/io/memorystream.h>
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

	XM_SAMPLE_FLAG_LOOP					= F_BIT(0),
	XM_SAMPLE_FLAG_LOOP_PINGPONG		= F_BIT(1),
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
// Description:	N/A
// ----------------------------------------------------------------
struct XM_Header
{
	char	m_aIdentifier[17];
	char	m_aSongName[20];
	uint8	m_Dummy1A;
	char	m_aTrackerName[20];
	uint16	m_Version;
	uint32	m_HeaderSize;
	uint16	m_nOrders;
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
// Description:	N/A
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
// Description:	N/A
// ----------------------------------------------------------------
struct XM_EnvelopePoint
{
	uint16	x;
	uint16	y;
};

// ----------------------------------------------------------------
// Struct:		XM_Instrument
// Description:	N/A
// ----------------------------------------------------------------
struct XM_Instrument
{
	int32 m_HeaderSize;
	char m_aName[22];
	uint8 m_Type;
	uint16 m_nSamples;
	int32 m_SampleHeaderSize;
	uint8 m_aNoteToSample[96];
	XM_EnvelopePoint m_aVolumeEnvelopePoints[12];
	XM_EnvelopePoint m_aPanningEnvelopePoints[12];
	uint8 m_nVolumeEnvelopePoints;
	uint8 m_nPanningEnvelopePoints;
	uint8 m_VolumeSustainPoint;
	uint8 m_VolumeLoopStartPoint;
	uint8 m_VolumeLoopEndPoint;
	uint8 m_PanningSustainPoint;
	uint8 m_PanningLoopStartPoint;
	uint8 m_PanningLoopEndPoint;
	uint8 m_VolumeEnvelopeType;
	uint8 m_PanningEnvelopeType;
	uint8 m_VibratoType;
	uint8 m_VibratoSweep;
	uint8 m_VibratoDepth;
	uint8 m_VibratoRate;
	uint16 m_FadeOut;
	uint8 m_MIDIOn;
	uint8 m_MIDIChannel;
	int16 m_MIDIProgram;
	int16 m_MIDIBend;
	int8 m_Mute;
	uint8 m_aReserved[15];
	XM_Sample m_aSamples[32];
};

// ----------------------------------------------------------------
// Function:	XM_ComputeEnvelopeTable
// Description:	N/A
// ----------------------------------------------------------------
static bool XM_ComputeEnvelopeTable(int nPoints, XM_EnvelopePoint pPoints[12], uint16& rTableSize, uint16 *&pTable)
{
	if (nPoints > 12)
	{
		FLog::Warning("XM: Too many envelope points");
		return false;
	}

	// Sometimes the first point is at x = 1. I don't know how that could be how that could happen but we snap it to 0
	pPoints[0].x = 0;

	// Validate: Some XM files have points with non-sense data but still plays well in FT2. FT2 stops at the point before one whose x doesn't increase until key off, so we drop the points from there on
	for (int i = 0; i < nPoints - 1; i++)
	{
		if (pPoints[i + 1].x <= pPoints[i].x)
		{
			FLog::Warning("XM: Invalid envelope point, skipping");

			// 'i' was the last valid point
			nPoints = i + 1;
			break;
		}
	}

	// FT2 still runs an enabled envelope with fewer than 2 points and holds the level of the first point
	if (nPoints < 2)
	{
		rTableSize = 1;
		pTable = new uint16 [1];
		pTable[0] = uint16(pPoints[0].y << 8);

		return true;
	}

	// Allocate table
	rTableSize = pPoints[nPoints - 1].x + 1;
	pTable = new uint16 [rTableSize];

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
				pTable[x] = uint16(pPoints[iPoint0].y << 8);
				break;
			}

			iPoint1 = FMin(iPoint0 + 1, nPoints - 1);
		}

		const int dx = pPoints[iPoint1].x - pPoints[iPoint0].x;
		const int y0 = pPoints[iPoint0].y;
		const int y1 = pPoints[iPoint1].y;

		F_ASSERT(dx > 0);
		F_ASSERT(x >= pPoints[iPoint0].x && x < pPoints[iPoint1].x);

		// FT2 steps from each point in 8.8 fixed point with the step truncated toward zero
		const int Step = (y1 - y0) * 256 / dx;
		pTable[x] = uint16(y0 * 256 + (x - pPoints[iPoint0].x) * Step);
	}

	return true;
}

// ----------------------------------------------------------------
// Function:	XM_LoadPattern
// Description:	N/A
// ----------------------------------------------------------------
static bool XM_LoadPattern(FReader& rStream, FModulePattern& rPattern, int nChannels, uint16 Version)
{
	// Version 0x0102 stores the pattern length in one byte
	const uint32 MinHeaderSize = Version == 0x0102 ? 8 : 9;

	uint32 PatternHeaderSize;
	uint8 PatternPackingType;
	uint16 PatternLength;
	uint16 PatternDataSize;

	F_MOD_HANDLE_IO(rStream.ReadLE(PatternHeaderSize));

	if (PatternHeaderSize < MinHeaderSize)
	{
		FLog::Error("XM: Invalid pattern header size");
		return false;
	}

	F_MOD_HANDLE_IO(rStream.ReadLE(PatternPackingType));

	if (Version == 0x0102)
	{
		// The length is stored minus one
		uint8 PatternLength8;
		F_MOD_HANDLE_IO(rStream.ReadLE(PatternLength8));
		PatternLength = uint16(PatternLength8 + 1);
	}
	else
	{
		F_MOD_HANDLE_IO(rStream.ReadLE(PatternLength));
	}

	F_MOD_HANDLE_IO(rStream.ReadLE(PatternDataSize));

	if (PatternHeaderSize > MinHeaderSize)
		F_MOD_HANDLE_IO(rStream.Seek(FSeekOrigin::CURRENT, PatternHeaderSize - MinHeaderSize));

	FArray<FModuleNote> Notes;

	if (PatternDataSize > 0)
	{
		const int nNotes = PatternLength * nChannels;
		if (uint(nNotes) > uint(FNumericLimits<uint16>::GetMax())) {
			FLog::Error("XM: Too many notes (%i) in pattern", nNotes);
			return false;
		}

		for (int j = 0; j < nNotes; j++)
		{
			FModuleNote Note;
			Note.m_Index = uint16(j);

			uint8 Mask;
			F_MOD_HANDLE_IO(rStream.ReadLE(Mask));

			if (!(Mask & XM_PATTERN_ENTRY_PACKED))
			{
				Note.m_NoteNumber = Mask - 1;
				Mask = 0xFE;
			}
			if (Mask & XM_PATTERN_ENTRY_NOTE)
			{
				F_MOD_HANDLE_IO(rStream.ReadLE(Note.m_NoteNumber));
				Note.m_NoteNumber--;
			}
			if (Mask & XM_PATTERN_ENTRY_INSTRUMENT)
			{
				F_MOD_HANDLE_IO(rStream.ReadLE(Note.m_iInstrument));
				Note.m_iInstrument--;
			}
			if (Mask & XM_PATTERN_ENTRY_VOLUME_COLUMN)
				F_MOD_HANDLE_IO(rStream.ReadLE(Note.m_VolumeColumn));
			if (Mask & XM_PATTERN_ENTRY_EFFECT)
				F_MOD_HANDLE_IO(rStream.ReadLE(Note.m_Effect));
			if (Mask & XM_PATTERN_ENTRY_EFFECT_PARAM)
				F_MOD_HANDLE_IO(rStream.ReadLE(Note.m_EffectParam));

			// Kill invalid note numbers
			if (Note.m_NoteNumber < -1 || Note.m_NoteNumber > 96)
			{
				FLog::Warning("XM: Invalid note number %i", (uint8)Note.m_NoteNumber);
				Note.m_NoteNumber = -1;
			}

			// Key Off
			if (Note.m_NoteNumber == XM_NOTE_KEY_OFF)
				Note.m_NoteNumber = F_MOD_NOTE_KEY_OFF;

			// Only add non-empty nodes
			if (!Note.IsEmpty())
				Notes.PushBack(Note);
		}
	}

	// FT2 plays a pattern without notes with the default length of 64 rows
	if (Notes.IsEmpty())
		rPattern.ConstructEmpty(64);
	else
		rPattern.Construct(Notes, PatternLength);

	return true;
}

// ----------------------------------------------------------------
// Function:	XM_LoadInstrument
// Description:	Loads the instrument and sample headers
// ----------------------------------------------------------------
static bool XM_LoadInstrument(FReader& rStream, XM_Instrument& rXMInstrument, FModuleInstrument& rInstrument, FModuleInfo* pInfo)
{
	FMemory::Zero(rXMInstrument);

	// Read header size
	F_MOD_HANDLE_IO(rStream.ReadLE(rXMInstrument.m_HeaderSize));

	// Not sure what this means but at least one module had this
	if (rXMInstrument.m_HeaderSize == 0)
	{
		F_MOD_HANDLE_IO(rStream.Seek(FSeekOrigin::CURRENT, -4));
		return true;
	}

	// Check for corrupt headers
	if (rXMInstrument.m_HeaderSize > 263)
	{
		FLog::Error("XM: Instrument header size %i is larger than 263 (corrupt file?)", rXMInstrument.m_HeaderSize);
		return false;
	}

	// Read header
	// Use a temporary memory stream to read the header because the header size is serialized and does not necessarily match the struct
	FMemoryWriter HeaderWriter;
	const int HeaderReadSize = rXMInstrument.m_HeaderSize - 4;
	if (HeaderReadSize > 0)
		F_MOD_HANDLE_IO(rStream.Pipe(HeaderWriter, HeaderReadSize) == HeaderReadSize);

	FMemoryReader HeaderReader(HeaderWriter);
	HeaderReader.ReadNE(rXMInstrument.m_aName);
	HeaderReader.ReadLE(rXMInstrument.m_Type);
	HeaderReader.ReadLE(rXMInstrument.m_nSamples);
	HeaderReader.ReadLE(rXMInstrument.m_SampleHeaderSize);
	HeaderReader.ReadLE(rXMInstrument.m_aNoteToSample);

	for (int i = 0; i < 12; i++)
	{
		HeaderReader.ReadLE(rXMInstrument.m_aVolumeEnvelopePoints[i].x);
		HeaderReader.ReadLE(rXMInstrument.m_aVolumeEnvelopePoints[i].y);
	}

	for (int i = 0; i < 12; i++)
	{
		HeaderReader.ReadLE(rXMInstrument.m_aPanningEnvelopePoints[i].x);
		HeaderReader.ReadLE(rXMInstrument.m_aPanningEnvelopePoints[i].y);
	}

	HeaderReader.ReadLE(rXMInstrument.m_nVolumeEnvelopePoints);
	HeaderReader.ReadLE(rXMInstrument.m_nPanningEnvelopePoints);
	HeaderReader.ReadLE(rXMInstrument.m_VolumeSustainPoint);
	HeaderReader.ReadLE(rXMInstrument.m_VolumeLoopStartPoint);
	HeaderReader.ReadLE(rXMInstrument.m_VolumeLoopEndPoint);
	HeaderReader.ReadLE(rXMInstrument.m_PanningSustainPoint);
	HeaderReader.ReadLE(rXMInstrument.m_PanningLoopStartPoint);
	HeaderReader.ReadLE(rXMInstrument.m_PanningLoopEndPoint);
	HeaderReader.ReadLE(rXMInstrument.m_VolumeEnvelopeType);
	HeaderReader.ReadLE(rXMInstrument.m_PanningEnvelopeType);
	HeaderReader.ReadLE(rXMInstrument.m_VibratoType);
	HeaderReader.ReadLE(rXMInstrument.m_VibratoSweep);
	HeaderReader.ReadLE(rXMInstrument.m_VibratoDepth);
	HeaderReader.ReadLE(rXMInstrument.m_VibratoRate);
	HeaderReader.ReadLE(rXMInstrument.m_FadeOut);
	HeaderReader.ReadLE(rXMInstrument.m_MIDIOn);
	HeaderReader.ReadLE(rXMInstrument.m_MIDIChannel);
	HeaderReader.ReadLE(rXMInstrument.m_MIDIProgram);
	HeaderReader.ReadLE(rXMInstrument.m_MIDIBend);
	HeaderReader.ReadLE(rXMInstrument.m_Mute);
	HeaderReader.ReadNE(rXMInstrument.m_aReserved);

	for (int i = 0; i < 32; i++)
	{
		XM_Sample& rXMSample = rXMInstrument.m_aSamples[i];
		HeaderReader.ReadLE(rXMSample.m_DataLength);
		HeaderReader.ReadLE(rXMSample.m_LoopStart);
		HeaderReader.ReadLE(rXMSample.m_LoopLength);
		HeaderReader.ReadLE(rXMSample.m_Volume);
		HeaderReader.ReadLE(rXMSample.m_FineTune);
		HeaderReader.ReadLE(rXMSample.m_Flags);
		HeaderReader.ReadLE(rXMSample.m_Panning);
		HeaderReader.ReadLE(rXMSample.m_RelativeNote);
		HeaderReader.ReadLE(rXMSample.m_Reserved);
		HeaderReader.ReadNE(rXMSample.m_aName);
	}

	// 32 samples is the max
	if (rXMInstrument.m_nSamples > 32)
	{
		FLog::Error("XM: Instrument have more than 32 samples (corrupt file?)");
		return false;
	}

	// Add instrument info
	if (pInfo)
	{
		FString Name(rXMInstrument.m_aName, sizeof(rXMInstrument.m_aName));
		Name.TrimTrailing();
		pInfo->m_InstrumentNames.PushBack(Name);
	}

	// Read samples
	if (rXMInstrument.m_nSamples > 0)
	{
		// Copy some data from XM instrument to internal instrument
		FMemory::Copy(rInstrument.m_aNoteToSample, rXMInstrument.m_aNoteToSample, 96);
		rInstrument.m_VolumeEnvelope.m_Flags = rXMInstrument.m_VolumeEnvelopeType;
		rInstrument.m_PanningEnvelope.m_Flags = rXMInstrument.m_PanningEnvelopeType;
		rInstrument.m_Vibrato.m_Type = rXMInstrument.m_VibratoType;
		rInstrument.m_Vibrato.m_Sweep = rXMInstrument.m_VibratoSweep;
		rInstrument.m_Vibrato.m_Depth = rXMInstrument.m_VibratoDepth;
		rInstrument.m_Vibrato.m_Rate = rXMInstrument.m_VibratoRate;
		rInstrument.m_FadeOut = rXMInstrument.m_FadeOut;
		rInstrument.m_bValid = true;

		// Check for invalid sample indices
		for (int i = 0; i < 96; i++)
		{
			if (rInstrument.m_aNoteToSample[i] >= rXMInstrument.m_nSamples)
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
		if (rInstrument.HasVolumeEnvelope())
		{
			if (!XM_ComputeEnvelopeTable(rXMInstrument.m_nVolumeEnvelopePoints, rXMInstrument.m_aVolumeEnvelopePoints, rInstrument.m_VolumeEnvelope.m_TableSize, rInstrument.m_VolumeEnvelope.m_pTable))
				rInstrument.m_bValid = false;

			rInstrument.m_VolumeEnvelope.m_SustainPoint = rXMInstrument.m_aVolumeEnvelopePoints[rXMInstrument.m_VolumeSustainPoint].x;
			// Dropped points can leave the loop start outside the table
			rInstrument.m_VolumeEnvelope.m_LoopStart = uint16(FMin(int(rXMInstrument.m_aVolumeEnvelopePoints[rXMInstrument.m_VolumeLoopStartPoint].x), int(rInstrument.m_VolumeEnvelope.m_TableSize) - 1));
			rInstrument.m_VolumeEnvelope.m_LoopEnd = rXMInstrument.m_aVolumeEnvelopePoints[rXMInstrument.m_VolumeLoopEndPoint].x;
		}
		else
		{
			// Keep the other flags since FT2's Lxx checks the sustain flag of a disabled volume envelope
			rInstrument.m_VolumeEnvelope.m_Flags &= ~FModuleInstrument::ENVELOPE_FLAG_ON;
		}

		// Panning envelope
		if (rInstrument.HasPanningEnvelope())
		{
			if (!XM_ComputeEnvelopeTable(rXMInstrument.m_nPanningEnvelopePoints, rXMInstrument.m_aPanningEnvelopePoints, rInstrument.m_PanningEnvelope.m_TableSize, rInstrument.m_PanningEnvelope.m_pTable))
				rInstrument.m_bValid = false;

			rInstrument.m_PanningEnvelope.m_SustainPoint = rXMInstrument.m_aPanningEnvelopePoints[rXMInstrument.m_PanningSustainPoint].x;
			// Dropped points can leave the loop start outside the table
			rInstrument.m_PanningEnvelope.m_LoopStart = uint16(FMin(int(rXMInstrument.m_aPanningEnvelopePoints[rXMInstrument.m_PanningLoopStartPoint].x), int(rInstrument.m_PanningEnvelope.m_TableSize) - 1));
			rInstrument.m_PanningEnvelope.m_LoopEnd = rXMInstrument.m_aPanningEnvelopePoints[rXMInstrument.m_PanningLoopEndPoint].x;
		}
		else
			rInstrument.m_PanningEnvelope.m_Flags = 0;

		// Allocate samples
		rInstrument.AllocateSamples(rXMInstrument.m_nSamples);

		for (int j = 0; j < rXMInstrument.m_nSamples; j++)
		{
			XM_Sample& rXMSample = rXMInstrument.m_aSamples[j];

			// Read sample
			F_MOD_HANDLE_IO(rStream.ReadNE(rXMSample));

			FModuleSample& rSample = rInstrument.GetSample(j);

			if (rXMSample.m_DataLength > 0)
			{
				rSample.m_bValid = true;
				rSample.m_Volume = rXMSample.m_Volume;
				rSample.m_Panning = rXMSample.m_Panning;
				rSample.m_LoopStart = rXMSample.m_LoopStart;
				rSample.m_LoopEnd = rXMSample.m_LoopStart + rXMSample.m_LoopLength;
				rSample.m_FineTune = rXMSample.m_FineTune;
				rSample.m_RelativeNote = rXMSample.m_RelativeNote;

				if (rXMSample.m_Flags & XM_SAMPLE_FLAG_LOOP_PINGPONG)
					rSample.m_LoopMode = FModuleWaveform::LOOP_BIDIRECTIONAL;
				else if (rXMSample.m_Flags & XM_SAMPLE_FLAG_LOOP)
					rSample.m_LoopMode = FModuleWaveform::LOOP_FORWARD;
				else
					rSample.m_LoopMode = FModuleWaveform::LOOP_NONE;
			}
			else
				rSample.m_bValid = false;
		}
	}

	return true;
}

// ----------------------------------------------------------------
// Function:	XM_LoadSampleData
// Description:	Loads the sample data of an instrument
// ----------------------------------------------------------------
static bool XM_LoadSampleData(FReader& rStream, const XM_Instrument& XMInstrument, FModuleInstrument& rInstrument)
{
	FArray<int8> SampleData;

	for (int j = 0; j < XMInstrument.m_nSamples; j++)
	{
		const XM_Sample& XMSample = XMInstrument.m_aSamples[j];

		if (XMSample.m_DataLength > 0)
		{
			FModuleSample& rSample = rInstrument.GetSample(j);

			// Non-standard XM: Check for ADPCM	sample
			if (XMSample.m_Reserved == 0xAD && !(XMSample.m_Flags & (XM_SAMPLE_FLAG_FLAG_16BIT | XM_SAMPLE_FLAG_FLAG_STEREO)))
			{
				FLog::Error("XM: Non-standard ADPCM samples not supported");
				return false;
			}

			// Non-standard XM: Check for stereo sample
			if (XMSample.m_Flags & XM_SAMPLE_FLAG_FLAG_STEREO)
			{
				FLog::Error("XM: Non-standard stereo samples not supported");
				return false;
			}

			if (XMSample.m_Flags & XM_SAMPLE_FLAG_FLAG_16BIT)
			{
				rSample.m_nSamples = XMSample.m_DataLength >> 1;
				rSample.m_LoopStart >>= 1;
				rSample.m_LoopEnd >>= 1;

				SampleData.SetNum(XMSample.m_DataLength);
				SampleData.SetMemoryZero();

				int16* pSampleData16 = (int16*)SampleData.GetPtr();
				F_MOD_HANDLE_IO(rStream.Read(pSampleData16, XMSample.m_DataLength) == XMSample.m_DataLength);

				// Byte swap and convert from delta to absolute
				int16 PCM = 0;
				for (int s = 0; s < rSample.m_nSamples; s++)
				{
					int16& rData = pSampleData16[s];
					FCpu::ByteSwapLEtoCPU(rData);
					PCM += rData;
					rData = PCM;
				}

				// Allocate waveform
				rSample.m_Waveform.Allocate(pSampleData16, rSample.m_nSamples);
			}
			else
			{
				rSample.m_nSamples = XMSample.m_DataLength;

				SampleData.SetNum(XMSample.m_DataLength);
				SampleData.SetMemoryZero();

				F_MOD_HANDLE_IO(rStream.Read(SampleData.GetPtr(),  XMSample.m_DataLength) == XMSample.m_DataLength);

				// Convert from delta to absolute
				int8 PCM = 0;
				for (int8& rData : SampleData)
				{
					PCM += rData;
					rData = PCM;
				}

				// Allocate waveform
				rSample.m_Waveform.Allocate(SampleData.GetPtr(), rSample.m_nSamples);
			}
		}
	}

	return true;
}

// ----------------------------------------------------------------
// Function:	LoadXM
// Description:	N/A
// ----------------------------------------------------------------
bool FModuleSong::LoadXM(FReader& rStream, const FModulePreferences&, FModuleInfo* pModuleInfo)
{
	// Read header
	XM_Header Header;
	F_MOD_HANDLE_IO(
		rStream.ReadNE(Header.m_aIdentifier) &&
		rStream.ReadNE(Header.m_aSongName) &&
		rStream.ReadLE(Header.m_Dummy1A) &&
		rStream.ReadNE(Header.m_aTrackerName) &&
		rStream.ReadLE(Header.m_Version) &&
		rStream.ReadLE(Header.m_HeaderSize) &&
		rStream.ReadLE(Header.m_nOrders) &&
		rStream.ReadLE(Header.m_RestartPosition) &&
		rStream.ReadLE(Header.m_nChannels) &&
		rStream.ReadLE(Header.m_nPatterns) &&
		rStream.ReadLE(Header.m_nInstruments) &&
		rStream.ReadLE(Header.m_Flags) &&
		rStream.ReadLE(Header.m_Speed) &&
		rStream.ReadLE(Header.m_Tempo)
	);

	// Check identifier
	if (FStringTools::Compare(Header.m_aIdentifier, "Extended Module: ", sizeof(Header.m_aIdentifier)))
	{
		FLog::Error("XM: Not an XM file");
		return false;
	}

	// Check 0x1A
	if (Header.m_Dummy1A != 0x1A)
	{
		FLog::Error("XM: 0x1A is 0x%X", Header.m_Dummy1A);
		return false;
	}

	// Check version
	if (Header.m_Version < 0x0102 || Header.m_Version > 0x0104)
	{
		FLog::Error("XM: Unsupported version (0x%X)", Header.m_Version);
		return false;
	}

	// Check limits
	if (Header.m_nChannels == 0 || Header.m_nChannels > F_MOD_MAX_CHANNELS)
	{
		FLog::Error("XM: %i channels, max is %i", Header.m_nChannels, F_MOD_MAX_CHANNELS);
		return false;
	}
	if (Header.m_nOrders > F_MOD_MAX_ORDERS)
	{
		FLog::Error("XM: %i orders, max is %i", Header.m_nOrders, F_MOD_MAX_ORDERS);
		return false;
	}
	if (Header.m_nPatterns > F_MOD_MAX_PATTERNS)
	{
		FLog::Error("XM: %i patterns, max is %i", Header.m_nPatterns, F_MOD_MAX_PATTERNS);
		return false;
	}

	// Read pattern orders
	F_MOD_HANDLE_IO(rStream.ReadArrayNE(m_aOrders, 256));

	// Count used patterns
	int nUsedPatterns = 0;
	for (int i = 0; i < Header.m_nOrders; i++)
	{
		if (m_aOrders[i] + 1 > nUsedPatterns)
			nUsedPatterns = m_aOrders[i] + 1;
	}

	F_MOD_HANDLE_IO(rStream.Seek(FSeekOrigin::BEGIN, 60 + Header.m_HeaderSize));

	// Allocate instruments
	FArray<XM_Instrument> XMInstruments;
	XMInstruments.SetNum(Header.m_nInstruments);
	AllocateInstruments(Header.m_nInstruments);

	// Versions before 0x0104 store all instrument and sample headers before the patterns and all sample data after them
	const bool bOldLayout = Header.m_Version < 0x0104;

	// Load instrument headers of the old layout
	if (bOldLayout)
	{
		for (int i = 0; i < Header.m_nInstruments; i++)
		{
			if (!XM_LoadInstrument(rStream, XMInstruments[i], m_Instruments[i], pModuleInfo))
				return false;
		}
	}

	// Load patterns
	{
		AllocatePatterns(FMax((int)Header.m_nPatterns, nUsedPatterns));

		for (int i = 0; i < Header.m_nPatterns; i++)
		{
			if (!XM_LoadPattern(rStream, m_Patterns[i], Header.m_nChannels, Header.m_Version))
				return false;
		}

		for (int i = Header.m_nPatterns; i < nUsedPatterns; i++)
			m_Patterns[i].ConstructEmpty(64); // Empty pattern with default length
	}

	// Load instruments
	for (int i = 0; i < Header.m_nInstruments; i++)
	{
		if (!bOldLayout && !XM_LoadInstrument(rStream, XMInstruments[i], m_Instruments[i], pModuleInfo))
			return false;

		if (!XM_LoadSampleData(rStream, XMInstruments[i], m_Instruments[i]))
			return false;
	}

	// Non-standard XM: Read comment if available
	bool bHaveComment = false;
	if (pModuleInfo && !rStream.IsEOF())
	{
		uint32 ExtSignature;
		if (rStream.ReadBE(ExtSignature) && ExtSignature == F_FOURCC('t','e','x','t'))
		{
			uint32 TextLength;
			if (rStream.ReadLE(TextLength))
			{
				pModuleInfo->m_Comment.SetLength(TextLength);
				rStream.Read(pModuleInfo->m_Comment.GetPtr(), TextLength);
			}

			bHaveComment = true;
		}
	}

	// Set initial panning
	for (int i = 0; i < F_MOD_MAX_CHANNELS; i++)
		m_aInitialPanning[i] = 128;

	// Initialize
	m_bLoaded = true;
	m_Tracker = FModuleSong::TRACKER_FT2;
	m_nOrders = Header.m_nOrders;
	m_nChannels = (uint8)Header.m_nChannels;
	m_FormatFlags = (Header.m_Flags & XM_FLAG_LINEAR_FREQUENCY_TABLE) ? FModuleChannel_FT2::FLAG_LINEAR_FREQUENCY_TABLE : 0;
	m_InitialTempo = (uint8)Header.m_Tempo;
	m_InitialSpeed = (uint8)FMax(int(Header.m_Speed), 1);
	m_InitialGlobalVolume = 64;
	m_iRestartPosition = Header.m_RestartPosition;

	if (m_iRestartPosition > m_nOrders || m_iRestartPosition >= 256)
		m_iRestartPosition = 0;

	// Module info
	if (pModuleInfo)
	{
		pModuleInfo->m_Name = FString(Header.m_aSongName, sizeof(Header.m_aSongName));
		pModuleInfo->m_Format = "XM (FastTracker 2)";
		pModuleInfo->m_TrackerName = FString(Header.m_aTrackerName, sizeof(Header.m_aTrackerName));

		if (pModuleInfo->m_TrackerName == "FastTracker v2.00   ")
		{
			// FT2 did not update the version number after v2.00, so it means nothing really
			pModuleInfo->m_TrackerName = "FastTracker v2.0X";

			// Try to detect ModPlug Tracker which saves zero-padded strings instead of space-padded
			if (pModuleInfo->m_Name.GetLength() < int(sizeof(Header.m_aSongName)) || m_nChannels > 32 || bHaveComment)
				pModuleInfo->m_TrackerName = "ModPlug Tracker";
		}
		else if (pModuleInfo->m_TrackerName == "FastTracker v 2.00  ")
			pModuleInfo->m_TrackerName = "ModPlug Tracker 1.0";
		else if (pModuleInfo->m_TrackerName == "*Converted  XM-File*")
			pModuleInfo->m_TrackerName = "DigiTrakker";

		pModuleInfo->m_Name.Replace('\0', ' ');
		pModuleInfo->m_Name.Trim();
		pModuleInfo->m_Comment.Replace('\0', ' ');
		pModuleInfo->m_Comment.Replace('\r', '\n');
		pModuleInfo->m_Comment.TrimTrailing();
		pModuleInfo->m_TrackerName.Trim();
	}

	return true;
}
