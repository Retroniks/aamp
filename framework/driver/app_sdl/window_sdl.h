// ----------------------------------------------------------------
// File: window_sdl.h
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <framework/app/window.h>

// ----------------------------------------------------------------
// Class:		FWindow_SDL
// Description: N/a
// ----------------------------------------------------------------
class FWindow_SDL : public FWindow
{
	F_CLASS_DECLARE(FWindow_SDL, FWindow);

public:
	FWindow_SDL(const FWindowCreateInfo&);
	~FWindow_SDL();

	// Show window
	virtual void Show();
	// Hide window
	virtual void Hide();
	// Set caption text
	virtual void SetCaption(const FString&);
	// Returns the window width and height
	virtual ivec2 GetSize() const;
	// Returns the drawable size of the window
	virtual ivec2 GetDrawableSize() const;
	// Returns the GPU rendering context or nullptr if not created
	virtual FGpuContext* GetGpuContext() { return m_pGpuContext;  }

	// Handle window event
	void OnEvent(const SDL_WindowEvent&);
	// Returns the SDL window pointer
	SDL_Window* GetSDLWindow() { return m_pWindow; }

private:
	SDL_Window* m_pWindow;
	FGpuContext* m_pGpuContext;
};
