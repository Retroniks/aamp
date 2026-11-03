// ----------------------------------------------------------------
// File: playlistsongwidget.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/container/propertykey.h>
#include <framework/ui/widget/ui_selectablewidget.h>

// ----------------------------------------------------------------
// Class:		APlaylistSongWidget
// Description:	List item of a song in the playlist
// ----------------------------------------------------------------
class APlaylistSongWidget : public FSelectableWidget
{
	F_CLASS_DECLARE(APlaylistSongWidget, FSelectableWidget);

public:
	APlaylistSongWidget();

	// Play the song on a double click
	virtual bool OnMouseDoubleClick(const FInputState& InputState, int Button) override;
	// Play the song on return and clear the filter on escape
	virtual bool OnKeyboardScanCode(const FInputState& State, const FInputEvent& Event, const FInputEventScanCode& ScanCode) override;
	// Paint the prefix icons, the text and the postfix icons
	virtual void Paint(const FStyleSheet* pStyleSheet, FCanvas* pCanvas, const FCanvasRect& Rect, int PaintFlags) const override;

	// Set the displayed text
	void SetText(const FString& Text) { m_Text = Text; }
	// Set the brush key of the icon before the text at the index or an empty key for none
	void SetPrefixIcon(int iIcon, const FHashKey& Icon) { m_aPrefixIcons[iIcon] = Icon; }
	// Set the brush key of the icon after the text at the index or an empty key for none
	void SetPostfixIcon(int iIcon, const FHashKey& Icon) { m_aPostfixIcons[iIcon] = Icon; }
	// Set the filtered order of the song in the playlist
	void SetOrder(int iOrder) { m_iOrder = iOrder; }
	// Set the song index of the song in the playlist
	void SetSongIndex(int iSong) { m_iSong = iSong; }

	// Get the displayed text
	const FString& GetText() const { return m_Text; }
	// Get the brush key of the icon before the text at the index
	const FHashKey& GetPrefixIcon(int iIcon) const { return m_aPrefixIcons[iIcon]; }
	// Get the brush key of the icon after the text at the index
	const FHashKey& GetPostfixIcon(int iIcon) const { return m_aPostfixIcons[iIcon]; }
	// Get the filtered order of the song in the playlist
	int GetOrder() const { return m_iOrder; }
	// Get the song index of the song in the playlist
	int GetSongIndex() const { return m_iSong; }

protected:
	// Calculate the size of the icons and the text
	virtual ivec2 CalculateDesiredSize(const FStyleSheet* pStyleSheet, FTextProcessor* pTextProcessor, const ivec2& LayoutSize) const override;

private:
	FString m_Text;
	FHashKey m_aPrefixIcons[2];
	FHashKey m_aPostfixIcons[2];

	int m_iOrder = -1;
	int m_iSong = -1;

	mutable FCachedDesiredSize m_CachedDesiredSize;
};
