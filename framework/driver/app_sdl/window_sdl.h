// ----------------------------------------------------------------
// File: window_sdl.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/app/window.h>

// ----------------------------------------------------------------
// Class:		FWindow_SDL
// Description: N/a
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
	// Returns the window width and height
	virtual ivec2 GetSize() const override;
	// Returns the drawable size of the window
	virtual ivec2 GetDrawableSize() const override;
	// Returns the GPU rendering context or nullptr if not created
	virtual FGpuContext* GetGpuContext() override { return m_pGpuContext;  }
	// Returns true if window have mouse focus
	virtual bool HaveMouseFocus() const { return m_bMouseFocus; }
	// Returns true if window have keyboard focus
	virtual bool HaveKeyboardFocus() const { return m_bKeyboardFocus; }

	// Create window
	void Create(const FWindowInfo&);
	// Handle window event
	void OnEvent(const SDL_WindowEvent&);
	// Returns the SDL window pointer
	SDL_Window* GetSDLWindow() { return m_pWindow; }

private:
	SDL_Window* m_pWindow;
	FGpuContext* m_pGpuContext;

	bool m_bMouseFocus;
	bool m_bKeyboardFocus;
};
