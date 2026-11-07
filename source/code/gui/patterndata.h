// ----------------------------------------------------------------
// File: patterndata.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/base.h>
#include <framework/base/container/array.h>

class FModuleSong;
class FModuleState;

// Pattern fields in display priority order
enum class APatternField
{
	NOTE,
	INSTRUMENT,
	EFFECT,
	VOLUME,
	COUNT
};

// ----------------------------------------------------------------
// Class:		APatternVis
// Description:	Caches the pattern text the way the tracker of the format shows it until the pattern changes
// ----------------------------------------------------------------
class APatternVis
{
	struct LRow
	{
		char m_aText[5];
	};

	struct LField
	{
		char m_aText[5];
	};

	struct LCell
	{
		LField m_aFields[int(APatternField::COUNT)];
	};

public:
	// Forgets the cached pattern
	void Clear();
	// Rebuilds the field and row text when the playing pattern changes
	void Update(const FModuleSong*, const FModuleState&);
	// Returns the number of rows in the cached pattern
	int GetNumRows() const { return m_Rows.GetNum(); }
	// Returns the number of digits of the widest instrument number
	int GetInstrumentChars() const { return m_InstrumentChars; }
	// Returns the number of digits of the last row number
	int GetRowChars() const { return m_RowChars; }
	// Returns a field or its empty marker
	const char* GetText(int iCell, APatternField Field) const;
	// Returns true if the cell has a value in the field
	bool HasText(int iCell, APatternField Field) const { return m_Cells[iCell].m_aFields[int(Field)].m_aText[0] != 0; }
	// Returns the row number
	const char* GetRowText(int iRow) const { return m_Rows[iRow].m_aText; }

private:
	FArray<LCell> m_Cells;
	FArray<LRow> m_Rows;
	int m_iPattern = -1;
	int m_InstrumentChars = 2;
	int m_RowChars = 2;
};

// ----------------------------------------------------------------
// Struct:		APatternLayout
// Description:	Pixel geometry shared by text, borders, visualizations and hit testing
// ----------------------------------------------------------------
struct APatternLayout
{
	struct LField
	{
		APatternField m_Field;
		// Horizontal extent within the cell
		int m_Left;
		int m_Right;
	};

	// Rows of a group share the border between them and the groups are apart
	static constexpr int ROWS_PER_GROUP = 16;

	// Chooses the richest layout that fits every channel, never with the volume field unless bVolumeColumn is set
	static APatternLayout Calculate(int Width, int CharWidth, int FontHeight, float32 DisplayScale, int nChannels, int InstrumentChars, int RowChars, bool bVolumeColumn);

	// Returns the top of a row relative to the top of the pattern
	int GetRowY(int iRow) const { return iRow / ROWS_PER_GROUP * m_GroupPitch + iRow % ROWS_PER_GROUP * m_RowStep; }
	// Returns the last row that starts at or above a non-negative distance from the top of the pattern, the first row of the next group in a gap
	int GetRowAt(int y) const { return y / m_GroupPitch * ROWS_PER_GROUP + FMin(y % m_GroupPitch / m_RowStep, ROWS_PER_GROUP); }
	// Returns the left edge of a channel relative to the left of the view
	int GetChannelX(int iChannel) const { return m_GutterWidth + m_ChannelGap + iChannel * (m_ColumnWidth + m_ChannelGap); }
	// Returns the channel at a distance from the left of the view or -1 in the gutter and the gaps, without an upper bound
	int GetChannelAt(int x) const;

	// Visible fields in screen order
	LField m_aFields[int(APatternField::COUNT)] = {};
	int m_nFields = 0;
	// Width of the row number gutter without the gap after it
	int m_GutterWidth = 0;
	// Width of a channel without the gap after it
	int m_ColumnWidth = 0;
	int m_ChannelGap = 0;
	int m_BorderWidth = 0;
	// Distance from the top and bottom of a row to the ends of the separators between its fields
	int m_SeparatorInset = 0;
	int m_TextInset = 0;
	// Height of a row including its top and bottom border
	int m_RowHeight = 0;
	// Distance between the tops of two rows in a group, which overlap by a border
	int m_RowStep = 0;
	// Distance between the tops of two groups
	int m_GroupPitch = 0;
	int m_HeaderHeight = 0;
};

// ----------------------------------------------------------------
// Struct:		APatternRows
// Description:	Visible row range and scrolling origin relative to the view
// ----------------------------------------------------------------
struct APatternRows
{
	// Includes partially visible rows and clips the range to the pattern
	static APatternRows Calculate(int Height, const APatternLayout&, const FModuleState&, int nRows);

	int m_iFirst = 0;
	int m_iEnd = 0;
	int m_PatternY = 0;
};
