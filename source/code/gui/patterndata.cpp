// ----------------------------------------------------------------
// File: patterndata.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <framework/base/math/math.h>
#include <framework/audio/mod/replayer/mod_replayer.h>
#include "patterndata.h"

// Digits of every base up to 36, which also name the effects
static constexpr char DIGITS[] = "0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ";
// The tracker order puts the volume before the effect
static constexpr APatternField SCREEN_ORDER[] = { APatternField::NOTE, APatternField::INSTRUMENT, APatternField::VOLUME, APatternField::EFFECT };

// ----------------------------------------------------------------
// Struct:		ANotation
// Description:	How the tracker of a format writes the numbers and symbols of a pattern
// ----------------------------------------------------------------
struct ANotation
{
	int m_Base = 16;
	int m_FirstInstrument = 1;
	bool m_bLetterEffects = false;
	const char* m_pKeyOff = "^^^";
};

// ----------------------------------------------------------------
// Function:	GetNotation
// Description:	N/A
// ----------------------------------------------------------------
static ANotation GetNotation(const FModuleTracker Tracker)
{
	ANotation Notation;
	switch (Tracker)
	{
		case FModuleTracker::IMPULSE_TRACKER:
			Notation.m_Base = 10;
			Notation.m_bLetterEffects = true;
			Notation.m_pKeyOff = "===";
			break;
		case FModuleTracker::SCREAM_TRACKER_3:
			Notation.m_Base = 10;
			Notation.m_bLetterEffects = true;
			break;
		case FModuleTracker::SCREAM_TRACKER_2:
			Notation.m_FirstInstrument = 0;
			Notation.m_bLetterEffects = true;
			break;
		case FModuleTracker::COMPOSER_669:
			Notation.m_bLetterEffects = true;
			break;
		case FModuleTracker::MASI:
		case FModuleTracker::MASI_OLD:
			Notation.m_FirstInstrument = 0;
			break;
		default:
			break;
	}

	return Notation;
}

// ----------------------------------------------------------------
// Function:	GetNumDigits
// Description:	Returns the number of digits of a value, at least two
// ----------------------------------------------------------------
static int GetNumDigits(int Value, const int Base)
{
	int nDigits = 2;
	for (int Limit = Base * Base; Value >= Limit; Limit *= Base)
		nDigits++;

	return nDigits;
}

// ----------------------------------------------------------------
// Function:	WriteNumber
// Description:	Formats a fixed width number without allocating strings
// ----------------------------------------------------------------
static void WriteNumber(char* pText, int Value, const int nDigits, const int Base)
{
	pText[nDigits] = 0;

	for (int i = nDigits; i--;)
	{
		pText[i] = DIGITS[Value % Base];
		Value /= Base;
	}
}

// ----------------------------------------------------------------
// Function:	WriteCommand
// Description:	Formats a command symbol in UTF-8 followed by one digit
// ----------------------------------------------------------------
static void WriteCommand(char* pText, const char* pSymbol, const char Digit)
{
	while (*pSymbol != 0)
		*pText++ = *pSymbol++;

	pText[0] = Digit;
	pText[1] = 0;
}

// ----------------------------------------------------------------
// Function:	WriteNote
// Description:	N/A
// ----------------------------------------------------------------
static void WriteNote(char* pText, const int NoteNumber, const ANotation& Notation)
{
	static constexpr char NOTE_NAMES[] = "C-C#D-D#E-F-F#G-G#A-A#B-";
	if (NoteNumber == F_MOD_NOTE_KEY_OFF)
	{
		FStringTools::Copy(pText, Notation.m_pKeyOff, 4);
	}
	else if (NoteNumber == F_MOD_NOTE_CUT)
	{
		FStringTools::Copy(pText, "^^^", 4);
	}
	else if (NoteNumber == F_MOD_NOTE_FADE)
	{
		FStringTools::Copy(pText, "~~~", 4);
	}
	else if (NoteNumber >= 0)
	{
		const int Pitch = NoteNumber % 12;
		pText[0] = NOTE_NAMES[Pitch * 2];
		pText[1] = NOTE_NAMES[Pitch * 2 + 1];
		pText[2] = DIGITS[NoteNumber / 12];
		pText[3] = 0;
	}
}

// ----------------------------------------------------------------
// Function:	WriteEffect
// Description:	Formats the effect as a digit or letter followed by its hexadecimal parameter
// ----------------------------------------------------------------
static void WriteEffect(char* pText, const FModuleNote& Note, const ANotation& Notation)
{
	if (Notation.m_bLetterEffects ? Note.m_Effect == 0 : Note.m_Effect == 0 && Note.m_EffectParam == 0)
		return;

	const int Effect = Note.m_Effect + (Notation.m_bLetterEffects ? 9 : 0);
	pText[0] = Effect < int(sizeof(DIGITS)) - 1 ? DIGITS[Effect] : '?';
	WriteNumber(pText + 1, Note.m_EffectParam, 2, 16);
}

// ----------------------------------------------------------------
// Function:	WriteVolume
// Description:	Formats the two character volume column the way the tracker of the format shows it
// ----------------------------------------------------------------
static void WriteVolume(char* pText, const FModuleNote& Note, const FModuleTracker Tracker)
{
	const int Volume = Note.m_VolumeColumn;
	switch (Tracker)
	{
		case FModuleTracker::FASTTRACKER_2:
		{
			// FT2 draws filled triangles for the fine volume and panning slides, which the font has as full height outlines and angle brackets
			static constexpr const char* COMMANDS[] = { "-", "+", "\xE2\x88\x87", "\xE2\x88\x86", "S", "V", "P", "<", ">", "M" };
			if (Volume == 0)
				return;
			if (Volume >= 0x10 && Volume < 0x60)
				WriteNumber(pText, Volume - 0x10, 2, 16);
			else
				WriteCommand(pText, Volume >= 0x60 ? COMMANDS[(Volume >> 4) - 6] : "?", DIGITS[Volume & 15]);
			break;
		}
		case FModuleTracker::IMPULSE_TRACKER:
		{
			// IT shows the volume and the panning in decimal and the commands as a letter and a digit, A - F for the volume and G - H for the panning
			if (!Note.HasMask(FModuleNote::MASK_VOLUME_COLUMN))
				return;

			if (Volume <= 64)
			{
				WriteNumber(pText, Volume, 2, 10);
			}
			else if (Volume >= 128 && Volume <= 192)
			{
				WriteNumber(pText, Volume - 128, 2, 10);
			}
			else if (Volume <= 124 || (Volume >= 193 && Volume <= 212))
			{
				const int Command = Volume <= 124 ? Volume - 65 : Volume - 193 + 60;
				pText[0] = DIGITS[10 + Command / 10];
				WriteNumber(pText + 1, Command % 10, 1, 10);
			}
			else
			{
				FStringTools::Copy(pText, "??", 3);
			}
			break;
		}
		case FModuleTracker::SCREAM_TRACKER_3:
			// ST3 shows the volume in decimal and zero means none
			if (Volume != 0)
				WriteNumber(pText, Volume - 1, 2, 10);
			break;
		case FModuleTracker::SCREAM_TRACKER_2:
		case FModuleTracker::MASI:
		case FModuleTracker::MASI_OLD:
			if (Note.HasMask(FModuleNote::MASK_VOLUME_COLUMN))
				WriteNumber(pText, Volume, 2, 16);
			break;
		default:
			// PTM, 669 and MDL reserve zero for an absent volume
			if (Volume != 0)
				WriteNumber(pText, Volume - 1, 2, 16);
			break;
	}
}

// ----------------------------------------------------------------
// Function:	Clear
// Description:	N/A
// ----------------------------------------------------------------
void APatternVis::Clear()
{
	m_Cells.Clear();
	m_Rows.Clear();
	m_iPattern = -1;
	m_InstrumentChars = 2;
	m_RowChars = 2;
}

// ----------------------------------------------------------------
// Function:	Update
// Description:	N/A
// ----------------------------------------------------------------
void APatternVis::Update(const FModuleSong* pSong, const FModuleState& State)
{
	const int iPattern = State.GetPattern();
	if (iPattern == m_iPattern)
		return;

	const FModulePattern& Pattern = pSong->GetPattern(iPattern);
	const FModuleTracker Tracker = pSong->GetTracker();
	const ANotation Notation = GetNotation(Tracker);
	const int nRows = Pattern.GetNumRows();

	m_iPattern = iPattern;
	m_InstrumentChars = 2;
	m_RowChars = GetNumDigits(nRows - 1, Notation.m_Base);
	m_Rows.SetNum(nRows);
	for (int i = 0; i < nRows; i++)
		WriteNumber(m_Rows[i].m_aText, i, GetNumDigits(i, Notation.m_Base), Notation.m_Base);

	m_Cells.SetNum(nRows * pSong->GetNumChannels());
	m_Cells.SetMemoryZero();
	for (const FModuleNote& Note : Pattern.GetNotes())
	{
		LCell& rCell = m_Cells[Note.m_Index];

		WriteNote(rCell.m_aFields[int(APatternField::NOTE)].m_aText, Note.m_NoteNumber, Notation);

		if (Note.m_iInstrument >= 0)
		{
			const int Instrument = Note.m_iInstrument + Notation.m_FirstInstrument;
			const int nDigits = GetNumDigits(Instrument, Notation.m_Base);
			m_InstrumentChars = FMax(m_InstrumentChars, nDigits);
			WriteNumber(rCell.m_aFields[int(APatternField::INSTRUMENT)].m_aText, Instrument, nDigits, Notation.m_Base);
		}

		WriteEffect(rCell.m_aFields[int(APatternField::EFFECT)].m_aText, Note, Notation);
		WriteVolume(rCell.m_aFields[int(APatternField::VOLUME)].m_aText, Note, Tracker);
	}
}

// ----------------------------------------------------------------
// Function:	GetText
// Description:	N/A
// ----------------------------------------------------------------
const char* APatternVis::GetText(int iCell, APatternField Field) const
{
	if (HasText(iCell, Field))
		return m_Cells[iCell].m_aFields[int(Field)].m_aText;

	switch (Field)
	{
		case APatternField::INSTRUMENT:
			return m_InstrumentChars == 2 ? "--" : "---";
		case APatternField::EFFECT:
			return "-00";
		case APatternField::VOLUME:
			return "--";
		default:
			return "---";
	}
}

// ----------------------------------------------------------------
// Function:	Calculate
// Description:	N/A
// ----------------------------------------------------------------
APatternLayout APatternLayout::Calculate(int Width, int CharWidth, int FontHeight, float32 DisplayScale, int nChannels, int InstrumentChars, int RowChars, bool bVolumeColumn)
{
	auto Scale = [DisplayScale](const float32 Value) { return FMax(1, FMath::RoundToInt32(Value * DisplayScale)); };

	APatternLayout Layout;
	Layout.m_BorderWidth = Scale(1.0f);
	Layout.m_ChannelGap = Scale(4.0f);
	Layout.m_SeparatorInset = Layout.m_BorderWidth + Scale(2.0f);
	Layout.m_TextInset = Layout.m_BorderWidth + Scale(1.0f);
	Layout.m_RowHeight = FontHeight + 2 * Layout.m_TextInset;
	Layout.m_RowStep = Layout.m_RowHeight - Layout.m_BorderWidth;
	Layout.m_GroupPitch = ROWS_PER_GROUP * Layout.m_RowStep + Layout.m_BorderWidth + Scale(2.0f);
	Layout.m_HeaderHeight = FontHeight * 2;

	const int Padding = 2 * (Layout.m_BorderWidth + Scale(2.0f));
	Layout.m_GutterWidth = RowChars * CharWidth + Padding;

	const int aFieldChars[int(APatternField::COUNT)] = { 3, InstrumentChars, 3, 2 };
	const auto GetFieldWidth = [&](const APatternField Field) { return aFieldChars[int(Field)] * CharWidth + Padding; };
	const auto Fits = [&](const int nFields)
	{
		int CellWidth = 0;
		for (int i = 0; i < nFields; i++)
			CellWidth += GetFieldWidth(APatternField(i));

		return Layout.m_GutterWidth + nChannels * (Layout.m_ChannelGap + CellWidth) <= Width;
	};

	// The fields that fit are taken in priority order, with the note always shown
	int nFields = bVolumeColumn ? 4 : 3;
	while (nFields > 1 && !Fits(nFields))
		nFields--;

	int Right = 0;
	for (const APatternField Field : SCREEN_ORDER)
	{
		if (int(Field) >= nFields)
			continue;

		const int Left = Right;
		Right += GetFieldWidth(Field);
		Layout.m_aFields[Layout.m_nFields++] = { Field, Left, Right };
	}
	Layout.m_ColumnWidth = Right;

	return Layout;
}

// ----------------------------------------------------------------
// Function:	GetChannelAt
// Description:	N/A
// ----------------------------------------------------------------
int APatternLayout::GetChannelAt(int x) const
{
	const int Pitch = m_ColumnWidth + m_ChannelGap;
	const int ChannelX = x - GetChannelX(0);
	if (ChannelX < 0 || ChannelX % Pitch >= m_ColumnWidth)
		return -1;

	return ChannelX / Pitch;
}

// ----------------------------------------------------------------
// Function:	Calculate
// Description:	N/A
// ----------------------------------------------------------------
APatternRows APatternRows::Calculate(int Height, const APatternLayout& Layout, const FModuleState& State, int nRows)
{
	APatternRows Rows;
	Rows.m_PatternY = Layout.m_HeaderHeight;
	if (Height <= Layout.m_HeaderHeight)
		return Rows;

	// The current row stays in the middle and scrolls toward the next one, which is further away at the end of a group
	const int iRow = State.GetLastRow();
	const int RowY = Layout.GetRowY(iRow);
	const int Scroll = (Layout.GetRowY(iRow + 1) - RowY) * State.GetLastTick() / FMax(State.GetSpeed(), 1);
	const int CenteredY = Rows.m_PatternY + (Height - Layout.m_HeaderHeight - Layout.m_RowHeight) / 2 - RowY - Scroll;

	// The view stops at the ends of the pattern and lets the current row move instead, with a short pattern at the top
	const int PatternHeight = nRows > 0 ? Layout.GetRowY(nRows - 1) + Layout.m_RowHeight : 0;
	Rows.m_PatternY = FMin(Layout.m_HeaderHeight, FMax(CenteredY, Height - PatternHeight));

	// The first row is the one whose bottom border shows at the top of the view
	const int Top = Layout.m_HeaderHeight - Rows.m_PatternY - Layout.m_BorderWidth;
	const int Bottom = Height - Rows.m_PatternY;
	Rows.m_iFirst = FClamp(Top > 0 ? Layout.GetRowAt(Top) : 0, 0, nRows);
	Rows.m_iEnd = FClamp(Bottom > 0 ? Layout.GetRowAt(Bottom - 1) + 1 : 0, Rows.m_iFirst, nRows);

	return Rows;
}
