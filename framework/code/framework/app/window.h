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
#include <framework/graphics/gpu/gpu_types.h>

class FPath;
class FWindow;
class FGpuContext;

// ----------------------------------------------------------------
// Struct:		FWindowFramebufferType
// Description:	N/A
// ----------------------------------------------------------------
enum class FWindowFramebufferType {
	// Hardware accelerated
	GPU,
	// Software
	CPU
};

// ----------------------------------------------------------------
// Struct:		FWindowGpuContextInfo
// Description:	N/A
// ----------------------------------------------------------------
struct FWindowGpuContextInfo
{
	// Name GPU context class
	FString m_ClassName;
	// Name of application
	FString m_ApplicationName;
	// Shared resources with context
	FGpuContext* m_pShareContext = nullptr;
	// Default swap interval
	FGpuSwapInterval m_SwapInterval = FGpuSwapInterval::VSYNC;
	// Set to true to create a debug context with driver validation, if supported
	bool m_bValidation = false;
	// Prefer a discrete GPU when selecting the rendering device, if available
	bool m_bFavorDiscreteGPU = true;
};

// ----------------------------------------------------------------
// Struct:		FWindowInfo
// Description:	N/A
// ----------------------------------------------------------------
struct FWindowInfo
{
	// Window caption
	FString m_Caption = "Window";

	// Window position
	ivec2 m_Position = ivec2(0, 0);
	// Window size
	ivec2 m_Size = ivec2(1280, 720);

	// Window is created as hidden
	bool m_bHidden = false;
	// Attempt to conceal the window until the first frame is presented
	bool m_bConcealUntilFirstPresent = false;
	// Window is centered
	bool m_bCentered = true;
	// Window is maximized
	bool m_bMaximized = false;
	// Window is resizable
	bool m_bResizeable = false;
	// Attempt to render window content during resize, might not work on all platforms
	bool m_bResizeContent = false;

	// Window icon
	FBitmap m_Icon;
	// Framebuffer type
	FWindowFramebufferType m_FramebufferType = FWindowFramebufferType::GPU;
	// GPU context info
	FWindowGpuContextInfo m_GpuContextInfo;
};

// ----------------------------------------------------------------
// Class:		FWindowCallbacks
// Description:	N/a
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
// Description:	N/a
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
	// Set window opacity in [0,1], returns false if unsupported by the platform
	virtual bool SetOpacity(float Opacity) pure;
	// Enable relative mouse mode, which hides the cursor, confines it to the window and restores its position on exit
	virtual bool SetRelativeMouseMode(bool bEnabled) pure;
	// Reveal a window created with m_bConcealUntilFirstPresent, call after the first frame is presented
	virtual void Reveal() pure;
	// Set caption text
	virtual void SetCaption(const FString&) pure;
	// Set window position
	virtual void SetPosition(const ivec2&) const pure;
	// Returns the window position
	virtual ivec2 GetPosition() const pure;
	// Returns the window width and height
	virtual ivec2 GetSize() const pure;
	// Set window maximized state
	virtual void SetMaximized(bool bMaximized) pure;
	// Returns true if window is maximized
	virtual bool IsMaximized() const pure;
	// Returns the last known non-maximized window position
	virtual ivec2 GetNormalPosition() const pure;
	// Returns the last known non-maximized window width and height
	virtual ivec2 GetNormalSize() const pure;
	// Returns the drawable size of the window
	virtual ivec2 GetDrawableSize() const pure;
	// Returns the OS display scale for the window
	virtual float32 GetDisplayScale() const pure;
	// Returns the GPU rendering context or nullptr if not created
	virtual FGpuContext* GetGpuContext() pure;
	// Returns native OS window handle
	virtual void* GetOSHandle() pure;
	// Returns true if window have mouse focus
	virtual bool HaveMouseFocus() const pure;
	// Returns true if window have keyboard focus
	virtual bool HaveKeyboardFocus() const pure;

	// Lock framebuffer for software rendering
	virtual uint32* LockFramebuffer() pure;
	// Unlock framebuffer and update window contents
	virtual void UnlockFramebuffer() pure;

	// Set window callback handler
	void SetCallbacks(FWindowCallbacks* pCallbacks) { m_pCallbacks = pCallbacks; }

protected:
	FWindowCallbacks* m_pCallbacks;
};
