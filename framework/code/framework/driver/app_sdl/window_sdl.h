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
	// Set caption text
	virtual void SetCaption(const FString&) override;
	// Set window position
	virtual void SetPosition(const ivec2&) const override;
	// Returns the window position
	virtual ivec2 GetPosition() const override;
	// Returns the window width and height
	virtual ivec2 GetSize() const override;
	// Returns the drawable size of the window
	virtual ivec2 GetDrawableSize() const override;
	// Returns the OS display scale for the window
	virtual float32 GetDisplayScale() const override;
	// Returns the GPU rendering context or nullptr if not created
	virtual FGpuContext* GetGpuContext() override { return m_pGpuContext; }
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
	bool Create(const FWindowInfo&);
	// Handle window event
	void OnEvent(const SDL_WindowEvent&);
	// Handle drop event
	void OnDropEvent(const SDL_DropEvent&);

public:
	SDL_Window* m_pSDLWindow;
	FGpuContext* m_pGpuContext;

	bool m_bMouseFocus;
	bool m_bKeyboardFocus;
	bool m_bResizeContent;
};
