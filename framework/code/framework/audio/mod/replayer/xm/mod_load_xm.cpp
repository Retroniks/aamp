// ----------------------------------------------------------------
// File: mod_load_xm.cpp
//
// Supported extensions:
// - Up to 64 channels and odd channel counts (FT2 has 2 - 32 in steps of 2)
// - Up to 255 instruments like MilkyTracker and OpenMPT (FT2 has 128)
// - Up to 32 samples per instrument (FT2 has 16)
// - Patterns of more than 256 rows as long as a pattern has at most 65535 cells
// - Song message in a ModPlug text chunk directly after the sample data
// - Stereo samples (sample flag bit 5), which FT2 ignores and plays as one mono sample of twice the length
// - ModPlug ADPCM samples (reserved byte 0xAD) of 8-bit mono samples
//
// Non-supported extensions:
// - Ogg Vorbis sample data is not detected and plays as noise
// - More than 64 channels fails to load
// - Other ModPlug and OpenMPT chunks (MIDI, PNAM, CNAM, CHFX, FXnn) and instrument and song extensions are ignored
// - OpenMPT effects (X5x - XAx, Yxx, Zxx, \xx, #xx) are ignored and volume column slides have no memory as in FT2
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <framework/base/cpu/numericlimits.h>
#include <framework/base/container/flatmap.h>
#include <framework/base/io/stream.h>
#include <framework/base/io/memorystream.h>
#include <framework/audio/mod/replayer/mod.h>
#include "mod_channel_ft2.h"

// XM constants
enum
{
	XM_MAX_NOTES						= 96,
	XM_MAX_ENVELOPE_POINTS				= 12,
	XM_MAX_INSTRUMENTS					= 255,
	XM_MAX_PATTERNS						= 256,

	XM_NOTE_KEY_OFF						= 96,

	XM_FLAG_LINEAR_FREQUENCY_TABLE		= F_BIT(0),

	XM_ENVELOPE_ON						= F_BIT(0),
	XM_ENVELOPE_SUSTAIN					= F_BIT(1),
	XM_ENVELOPE_LOOP					= F_BIT(2),

	XM_SAMPLE_FLAG_LOOP					= F_BIT(0),
	XM_SAMPLE_FLAG_LOOP_PINGPONG		= F_BIT(1),
	XM_SAMPLE_FLAG_FLAG_16BIT			= F_BIT(4),
	XM_SAMPLE_FLAG_FLAG_STEREO			= F_BIT(5), // Non-standard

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
	char m_aIdentifier[17];
	char m_aSongName[20];
	uint8 m_Dummy1A;
	char m_aTrackerName[20];
	uint16 m_Version;
	uint32 m_HeaderSize;
	uint16 m_nOrders;
	uint16 m_RestartPosition;
	uint16 m_nChannels;
	uint16 m_nPatterns;
	uint16 m_nInstruments;
	uint16 m_Flags;
	uint16 m_Speed;
	uint16 m_Tempo;
};

// ----------------------------------------------------------------
// Struct:		XM_Sample
// Description:	N/A
// ----------------------------------------------------------------
struct XM_Sample
{
	uint32 m_DataLength;
	int32 m_LoopStart;
	int32 m_LoopLength;
	uint8 m_Volume;
	sint8 m_FineTune;
	uint8 m_Flags;
	uint8 m_Panning;
	uint8 m_RelativeNote;
	uint8 m_Reserved;
	char m_aName[22];
};

// ----------------------------------------------------------------
// Struct:		XM_EnvelopePoint
// Description:	N/A
// ----------------------------------------------------------------
struct XM_EnvelopePoint
{
	uint16 x;
	uint16 y;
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
	uint8 m_aNoteToSample[XM_MAX_NOTES];
	XM_EnvelopePoint m_aVolumeEnvelopePoints[XM_MAX_ENVELOPE_POINTS];
	XM_EnvelopePoint m_aPanningEnvelopePoints[XM_MAX_ENVELOPE_POINTS];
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
// Function:	XM_LoadEnvelope
// Description:	Copies an envelope as FT2 loads it, points past the point count included
// ----------------------------------------------------------------
static void XM_LoadEnvelope(FModuleInstrument::LEnvelope& rEnvelope, const XM_EnvelopePoint aPoints[XM_MAX_ENVELOPE_POINTS], int nPoints, int iSustainPoint, int iLoopStart, int iLoopEnd, uint8 Flags)
{
	for (int i = 0; i < XM_MAX_ENVELOPE_POINTS; i++)
	{
		rEnvelope.m_aPoints[i].x = aPoints[i].x;
		rEnvelope.m_aPoints[i].y = int16(aPoints[i].y);
	}

	// FT2 doesn't validate the envelope. Clamp what it indexes the points with, the sustain point and loop end are only compared
	if (nPoints > XM_MAX_ENVELOPE_POINTS)
	{
		FLog::Warning("XM: Too many envelope points, clamping");
		nPoints = XM_MAX_ENVELOPE_POINTS;
	}

	if (iLoopStart >= XM_MAX_ENVELOPE_POINTS)
	{
		FLog::Warning("XM: Invalid envelope loop start, clamping");
		iLoopStart = XM_MAX_ENVELOPE_POINTS - 1;
	}

	rEnvelope.m_nPoints = uint8(nPoints);
	rEnvelope.m_iSustainStart = uint8(iSustainPoint);
	rEnvelope.m_iSustainEnd = uint8(iSustainPoint);
	rEnvelope.m_iLoopStart = uint8(iLoopStart);
	rEnvelope.m_iLoopEnd = uint8(iLoopEnd);
	rEnvelope.m_Flags = Flags & (XM_ENVELOPE_ON | XM_ENVELOPE_SUSTAIN | XM_ENVELOPE_LOOP);
}

// ----------------------------------------------------------------
// Function:	XM_LoadPattern
// Description:	N/A
// ----------------------------------------------------------------
static bool XM_LoadPattern(FReader& rStream, FModulePattern& rPattern, int nChannels, uint16 Version, FFlatMap<int, int>& rInvalidNotes, int& rnTruncatedPatterns)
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

		// FT2 reads the stored data size and ignores what the cells don't use. Cells past the end of the data read undefined memory in FT2 and are empty here
		FArray<uint8> PatternData;
		PatternData.SetNum(PatternDataSize);
		F_MOD_HANDLE_IO(rStream.Read(PatternData.GetPtr(), PatternDataSize) == PatternDataSize);

		int iData = 0;
		bool bTruncated = false;
		auto ReadByte = [&]() -> uint8
		{
			if (iData < PatternData.GetNum())
				return PatternData[iData++];

			bTruncated = true;
			return 0;
		};

		for (int j = 0; j < nNotes; j++)
		{
			FModuleNote Note;
			Note.m_Index = uint16(j);

			uint8 Mask = ReadByte();

			if (!(Mask & XM_PATTERN_ENTRY_PACKED))
			{
				Note.m_NoteNumber = Mask - 1;
				Mask = 0xFE;
			}
			if (Mask & XM_PATTERN_ENTRY_NOTE)
				Note.m_NoteNumber = sint8(ReadByte() - 1);
			if (Mask & XM_PATTERN_ENTRY_INSTRUMENT)
				Note.m_iInstrument = int16(ReadByte() - 1);
			if (Mask & XM_PATTERN_ENTRY_VOLUME_COLUMN)
				Note.m_VolumeColumn = ReadByte();
			if (Mask & XM_PATTERN_ENTRY_EFFECT)
				Note.m_Effect = ReadByte();
			if (Mask & XM_PATTERN_ENTRY_EFFECT_PARAM)
				Note.m_EffectParam = ReadByte();

			// Kill invalid note numbers
			if (Note.m_NoteNumber < -1 || Note.m_NoteNumber > 96)
			{
				++rInvalidNotes[uint8(Note.m_NoteNumber)];
				Note.m_NoteNumber = -1;
			}

			// Key Off
			if (Note.m_NoteNumber == XM_NOTE_KEY_OFF)
				Note.m_NoteNumber = F_MOD_NOTE_KEY_OFF;

			// Only add non-empty nodes
			if (!Note.IsEmpty())
				Notes.PushBack(Note);
		}

		if (bTruncated)
			rnTruncatedPatterns++;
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
static bool XM_LoadInstrument(FReader& rStream, XM_Instrument& rXMInstrument, FModuleInstrument& rInstrument, FArray<FUniquePtr<FModuleSample>>& rSamples, FModuleInfo* pInfo)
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
		F_MOD_HANDLE_IO(rStream.ReadTo(HeaderWriter, HeaderReadSize) == HeaderReadSize);

	FMemoryReader HeaderReader(HeaderWriter);
	HeaderReader.ReadNE(rXMInstrument.m_aName);
	HeaderReader.ReadLE(rXMInstrument.m_Type);
	HeaderReader.ReadLE(rXMInstrument.m_nSamples);
	HeaderReader.ReadLE(rXMInstrument.m_SampleHeaderSize);
	HeaderReader.ReadLE(rXMInstrument.m_aNoteToSample);

	for (int i = 0; i < XM_MAX_ENVELOPE_POINTS; i++)
	{
		HeaderReader.ReadLE(rXMInstrument.m_aVolumeEnvelopePoints[i].x);
		HeaderReader.ReadLE(rXMInstrument.m_aVolumeEnvelopePoints[i].y);
	}

	for (int i = 0; i < XM_MAX_ENVELOPE_POINTS; i++)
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
		for (int i = 0; i < XM_MAX_NOTES; i++)
			rInstrument.m_aKeyboard[i].m_iSample = rXMInstrument.m_aNoteToSample[i];
		rInstrument.m_Vibrato.m_Type = rXMInstrument.m_VibratoType;
		rInstrument.m_Vibrato.m_Sweep = rXMInstrument.m_VibratoSweep;
		rInstrument.m_Vibrato.m_Depth = rXMInstrument.m_VibratoDepth;
		rInstrument.m_Vibrato.m_Rate = rXMInstrument.m_VibratoRate;
		rInstrument.m_FadeOut = rXMInstrument.m_FadeOut;
		rInstrument.m_bValid = true;

		// Check for invalid sample indices
		for (int i = 0; i < XM_MAX_NOTES; i++)
		{
			if (rInstrument.m_aKeyboard[i].m_iSample >= rXMInstrument.m_nSamples)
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

		// Envelopes. FT2 keeps the points and flags of a disabled envelope and reads them in Lxx and key off
		XM_LoadEnvelope(rInstrument.m_VolumeEnvelope, rXMInstrument.m_aVolumeEnvelopePoints, rXMInstrument.m_nVolumeEnvelopePoints, rXMInstrument.m_VolumeSustainPoint, rXMInstrument.m_VolumeLoopStartPoint, rXMInstrument.m_VolumeLoopEndPoint, rXMInstrument.m_VolumeEnvelopeType);
		XM_LoadEnvelope(rInstrument.m_PanningEnvelope, rXMInstrument.m_aPanningEnvelopePoints, rXMInstrument.m_nPanningEnvelopePoints, rXMInstrument.m_PanningSustainPoint, rXMInstrument.m_PanningLoopStartPoint, rXMInstrument.m_PanningLoopEndPoint, rXMInstrument.m_PanningEnvelopeType);

		// Allocate samples
		rInstrument.AllocateSamples(rSamples, rXMInstrument.m_nSamples);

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
static void XM_LoadSampleData(FReader& rStream, const XM_Instrument& XMInstrument, FModuleInstrument& rInstrument, bool& rbTruncated)
{
	FArray<int8> SampleData;

	for (int j = 0; j < XMInstrument.m_nSamples; j++)
	{
		const XM_Sample& XMSample = XMInstrument.m_aSamples[j];

		if (XMSample.m_DataLength > 0)
		{
			FModuleSample& rSample = rInstrument.GetSample(j);

			// Non-standard XM: ModPlug ADPCM data of an 8-bit mono sample
			if (XMSample.m_Reserved == 0xAD && !(XMSample.m_Flags & (XM_SAMPLE_FLAG_FLAG_16BIT | XM_SAMPLE_FLAG_FLAG_STEREO)))
			{
				rSample.m_nSamples = XMSample.m_DataLength;

				FArray<uint8> Data;
				Data.SetNum(FModuleUtil::GetAdpcmSize(rSample.m_nSamples));
				const int nRead = int(rStream.Read(Data.GetPtr(), Data.GetNum()));
				if (nRead < Data.GetNum())
					rbTruncated = true;

				SampleData.SetNum(rSample.m_nSamples);
				SampleData.SetMemoryZero();
				FModuleUtil::DecodeAdpcm(Data.GetPtr(), nRead, SampleData.GetPtr(), rSample.m_nSamples);

				rSample.m_Waveform.Allocate(SampleData.GetPtr(), uint(rSample.m_nSamples));
				continue;
			}

			// Non-standard XM: A stereo sample stores the left channel and then the right one and its length and loop count both
			const bool b16Bit = (XMSample.m_Flags & XM_SAMPLE_FLAG_FLAG_16BIT) != 0;
			const bool bStereo = (XMSample.m_Flags & XM_SAMPLE_FLAG_FLAG_STEREO) != 0;
			const int nChannels = bStereo ? 2 : 1;
			const int Shift = (b16Bit ? 1 : 0) + (bStereo ? 1 : 0);
			rSample.m_nSamples = XMSample.m_DataLength >> Shift;
			rSample.m_LoopStart >>= Shift;
			rSample.m_LoopEnd >>= Shift;

			SampleData.SetNum(XMSample.m_DataLength);
			SampleData.SetMemoryZero();

			// FT2 doesn't check the sample data read. Missing data is undefined in FT2 and silent here
			if (rStream.Read(SampleData.GetPtr(), XMSample.m_DataLength) != XMSample.m_DataLength)
				rbTruncated = true;

			if (b16Bit)
			{
				int16* pSampleData16 = (int16*)SampleData.GetPtr();

				// Byte swap and convert from delta to absolute, which restarts for the right channel as in OpenMPT
				for (int c = 0; c < nChannels; c++)
				{
					int16 PCM = 0;
					for (int s = 0; s < rSample.m_nSamples; s++)
					{
						int16& rData = pSampleData16[c * rSample.m_nSamples + s];
						FCpu::ByteSwapLEtoCPU(rData);
						PCM += rData;
						rData = PCM;
					}
				}

				// Allocate waveform
				if (bStereo)
					rSample.m_Waveform.AllocateStereo(pSampleData16, pSampleData16 + rSample.m_nSamples, rSample.m_nSamples);
				else
					rSample.m_Waveform.Allocate(pSampleData16, rSample.m_nSamples);
			}
			else
			{
				int8* pSampleData8 = SampleData.GetPtr();

				// Convert from delta to absolute, which restarts for the right channel as in OpenMPT
				for (int c = 0; c < nChannels; c++)
				{
					int8 PCM = 0;
					for (int s = 0; s < rSample.m_nSamples; s++)
					{
						int8& rData = pSampleData8[c * rSample.m_nSamples + s];
						PCM += rData;
						rData = PCM;
					}
				}

				// Allocate waveform
				if (bStereo)
					rSample.m_Waveform.AllocateStereo(pSampleData8, pSampleData8 + rSample.m_nSamples, rSample.m_nSamples);
				else
					rSample.m_Waveform.Allocate(pSampleData8, rSample.m_nSamples);
			}
		}
	}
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
	if (Header.m_nPatterns > XM_MAX_PATTERNS)
	{
		FLog::Error("XM: %i patterns, max is %i", Header.m_nPatterns, XM_MAX_PATTERNS);
		return false;
	}
	if (Header.m_nInstruments > XM_MAX_INSTRUMENTS)
	{
		FLog::Error("XM: %i instruments, max is %i", Header.m_nInstruments, XM_MAX_INSTRUMENTS);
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
			if (!XM_LoadInstrument(rStream, XMInstruments[i], m_Instruments[i], m_Samples, pModuleInfo))
				return false;
		}
	}

	// Load patterns
	{
		AllocatePatterns(FMax((int)Header.m_nPatterns, nUsedPatterns));

		FFlatMap<int, int> InvalidNotes;
		int nTruncatedPatterns = 0;
		for (int i = 0; i < Header.m_nPatterns; i++)
		{
			if (!XM_LoadPattern(rStream, m_Patterns[i], Header.m_nChannels, Header.m_Version, InvalidNotes, nTruncatedPatterns))
				return false;
		}

		if (nTruncatedPatterns > 0)
			FLog::Warning("XM: Pattern data is truncated (%i patterns)", nTruncatedPatterns);

		for (auto It = InvalidNotes.GetIterator(); It.IsValid(); ++It)
			FLog::Warning("XM: Invalid note number %i (%i times)", It.GetKey(), *It);

		for (int i = Header.m_nPatterns; i < nUsedPatterns; i++)
			m_Patterns[i].ConstructEmpty(64); // Empty pattern with default length
	}

	// Load instruments. Truncated sample data loads like in FT2 when no instrument header follows it, the next header fails to read otherwise
	bool bSampleDataTruncated = false;
	for (int i = 0; i < Header.m_nInstruments; i++)
	{
		if (!bOldLayout && !XM_LoadInstrument(rStream, XMInstruments[i], m_Instruments[i], m_Samples, pModuleInfo))
			return false;

		XM_LoadSampleData(rStream, XMInstruments[i], m_Instruments[i], bSampleDataTruncated);
	}

	if (bSampleDataTruncated)
		FLog::Warning("XM: Sample data is truncated");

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
