// ----------------------------------------------------------------
// File: window.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/class.h>
#include <framework/base/math/vec2.h>
#include <framework/base/types/delegate.h>
#include <framework/base/container/staticstring.h>
#include <framework/graphics/raster/bitmap.h>

class FPath;
class FWindow;
class FGpuContext;

// ----------------------------------------------------------------
// Struct:		FWindowGpuContextInfo
// Description: N/A
// ----------------------------------------------------------------
struct FWindowGpuContextInfo
{
	FWindowGpuContextInfo()
	{
		m_SwapInterval = 0;
		m_bShare = false;
	}

	// Name GPU context class
	FString m_ClassName;
	// Default swap interval
	int m_SwapInterval;
	// Set to true to share resources with active context
	bool m_bShare;
};

// ----------------------------------------------------------------
// Struct:		FWindowInfo
// Description: N/A
// ----------------------------------------------------------------
struct FWindowInfo
{
	FWindowInfo()
	{
		m_Caption = "Window";
		m_Size = ivec2(1280, 720);
		m_bHidden = false;
		m_bCentered = true;
		m_bResizeable = false;
		m_bResizeContent = false;
	}

	// Window caption
	FString m_Caption;

	// Window position
	ivec2 m_Position;
	// Window size
	ivec2 m_Size;

	// Window is created as hidden
	bool m_bHidden;
	// Window is centered
	bool m_bCentered;
	// Window is resizable
	bool m_bResizeable;
	// Attempt to render window content during resize, might not work on all platforms
	bool m_bResizeContent;

	// Window icon
	FBitmap m_Icon;
	// GPU context info
	FWindowGpuContextInfo m_GpuContextInfo;
};

// ----------------------------------------------------------------
// Class:		FWindowCallbacks
// Description: N/a
// ----------------------------------------------------------------
class FWindowCallbacks : public FClass
{
	F_CLASS_DECLARE(FWindowCallbacks, FClass);

public:
	// On close window
	virtual void OnWindowClose(FWindow*) pure;
	// On window exposed (needs repaint)
	virtual void OnWindowExposed(FWindow*) pure;
	// On window focus changed
	virtual void OnWindowFocusChanged(FWindow*, bool bFocus) pure;
	// On resize window
	virtual void OnWindowResize(FWindow*, const ivec2& NewSize) pure;
	// On drop file
	virtual void OnDropFile(FWindow*, const FPath& File) pure;
	// On drop text
	virtual void OnDropText(FWindow*, const FString& Text) pure;
};

// ----------------------------------------------------------------
// Class:		FWindow
// Description: N/a
// ----------------------------------------------------------------
class FWindow : public FClass
{
	F_CLASS_DECLARE(FWindow, FClass);

public:
	FWindow() : m_pCallbacks(nullptr) { }

	// Show window
	virtual void Show() pure;
	// Hide window
	virtual void Hide() pure;
	// Set caption text
	virtual void SetCaption(const FString&) pure;
	// Set window position
	virtual void SetPosition(const ivec2&) const pure;
	// Returns the window position
	virtual ivec2 GetPosition() const pure;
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

	// Set window callback handler
	void SetCallbacks(FWindowCallbacks* pCallbacks) { m_pCallbacks = pCallbacks; }

protected:
	FWindowCallbacks* m_pCallbacks;
};
