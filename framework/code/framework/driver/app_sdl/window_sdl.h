// ----------------------------------------------------------------
// File: window_sdl.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/app/window.h>

struct SDL_Window;
struct SDL_WindowEvent;
struct SDL_DropEvent;

// ----------------------------------------------------------------
// Class:		FWindow_SDL
// Description:	N/A
// ----------------------------------------------------------------
class FWindow_SDL : public FWindow
{
	F_CLASS_DECLARE(FWindow_SDL, FWindow);

public:
	FWindow_SDL();
	~FWindow_SDL();

	// Show window
	virtual void Show() override;
	// Hide window
	virtual void Hide() override;
	// Set window opacity in [0,1], returns false if unsupported by the platform
	virtual bool SetOpacity(float Opacity) override;
	// Enable relative mouse mode, which hides the cursor, confines it to the window and restores its position on exit
	virtual bool SetRelativeMouseMode(bool bEnabled) override;
	// Reveal a window created concealed, call after the first frame is presented
	virtual void Reveal() override;
	// Set caption text
	virtual void SetCaption(const FString&) override;
	// Set window position
	virtual void SetPosition(const ivec2&) const override;
	// Returns the window position
	virtual ivec2 GetPosition() const override;
	// Returns the window width and height
	virtual ivec2 GetSize() const override;
	// Set window maximized state
	virtual void SetMaximized(bool bMaximized) override;
	// Returns true if window is maximized
	virtual bool IsMaximized() const override;
	// Returns true if window is minimized
	virtual bool IsMinimized() const override;
	// Returns the last known non-maximized window position
	virtual ivec2 GetNormalPosition() const override { return m_NormalPosition; }
	// Returns the last known non-maximized window width and height
	virtual ivec2 GetNormalSize() const override { return m_NormalSize; }
	// Returns the drawable size of the window
	virtual ivec2 GetDrawableSize() const override;
	// Returns the OS display scale for the window
	virtual float32 GetDisplayScale() const override;
	// Returns the refresh rate of the window display or 0 if unknown
	virtual float32 GetDisplayRefreshRate() const override;
	// Returns native OS window handle
	virtual void* GetOSHandle() override;
	// Returns true if window have mouse focus
	virtual bool HaveMouseFocus() const override { return m_bMouseFocus; }
	// Returns true if window have keyboard focus
	virtual bool HaveKeyboardFocus() const override { return m_bKeyboardFocus; }

	// Lock framebuffer for software rendering
	virtual uint32* LockFramebuffer() override;
	// Unlock framebuffer and update window contents
	virtual void UnlockFramebuffer() override;

	// Create window
	bool Create(const FWindowDesc&);

	// Returns the underlying SDL window
	SDL_Window* GetSDLWindow() const { return m_pSDLWindow; }
	// Returns true if window content is rendered during resize
	bool IsResizeContent() const { return m_bResizeContent; }
	// Handle window event
	void OnEvent(const SDL_WindowEvent&);
	// Handle drop event
	void OnDropEvent(const SDL_DropEvent&);

private:
	// Select the window icon for the current display scale
	void UpdateIcon();
	// Prepare window visibility during creation
	void PrepareStartupVisibility(bool bConceal);

private:
	SDL_Window* m_pSDLWindow;
	FIcon m_Icon;

	ivec2 m_NormalPosition;
	ivec2 m_NormalSize;
	ivec2 m_RelativeMouseRestorePosition;
	bool m_bTrackNormalGeometry;
	bool m_bMouseFocus;
	bool m_bKeyboardFocus;
	bool m_bResizeContent;
	bool m_bConcealed;
};
