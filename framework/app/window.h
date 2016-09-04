// ----------------------------------------------------------------
// File: window.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/class.h>
#include <framework/base/math/vec2.h>
#include <framework/base/types/delegate.h>
#include <framework/base/container/staticstring.h>

class FString;
class FGpuContext;

// ----------------------------------------------------------------
// Struct:		FWindowInfo
// Description: N/A
// ----------------------------------------------------------------
struct FWindowInfo
{
	FWindowInfo()
	{
		m_Caption = "Window";
		m_Width = 1280;
		m_Height = 720;
		m_bHidden = false;
		m_bResizeable = false;
		m_bShareContext = false;
	}

	// Window caption
	FString m_Caption;
	// Name GPU context class
	FStringHash m_GpuContextName;

	// Window width
	int m_Width;
	// Window height
	int m_Height;

	// Set to true to share resources with active context
	bool m_bShareContext;
	// Window is resizable
	bool m_bResizeable;
	// Window is created as hidden
	bool m_bHidden;
};

// ----------------------------------------------------------------
// Class:		FWindow
// Description: N/a
// ----------------------------------------------------------------
class FWindow : public FClass
{
	F_CLASS_DECLARE(FWindow, FClass);

public:
	// Show window
	virtual void Show() pure;
	// Hide window
	virtual void Hide() pure;
	// Set caption text
	virtual void SetCaption(const FString&) pure;
	// Returns the window width and height
	virtual ivec2 GetSize() const pure;
	// Returns the drawable size of the window
	virtual ivec2 GetDrawableSize() const pure;
	// Returns the GPU rendering context or nullptr if not created
	virtual FGpuContext* GetGpuContext() pure;
	// Returns true if window have mouse focus
	virtual bool HaveMouseFocus() const pure;
	// Returns true if window have keyboard focus
	virtual bool HaveKeyboardFocus() const pure;

	// On close window
	FMulticastDelegate0 m_OnClose;
	// On resize window
	FMulticastDelegate1<ivec2> m_OnResize;
};
