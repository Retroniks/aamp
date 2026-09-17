// ----------------------------------------------------------------
// File: inputdrv_sdl.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <framework/input/inputdrv.h>

// ----------------------------------------------------------------
// Class:		FInputDriver_SDL
// Description:	N/A
// ----------------------------------------------------------------
class FInputDriver_SDL : public FInputDriver
{
	F_CLASS_DECLARE(FInputDriver_SDL, FInputDriver);

	struct LGamepad
	{
		// Owning SDL gamepad, nullptr when the slot is free
		struct SDL_Gamepad* m_pGamepad = nullptr;
		// SDL instance id, which is arbitrary and never a device slot
		uint32 m_InstanceId = 0;
	};

public:
	~FInputDriver_SDL() { Uninstall(); }

	// Install driver
	virtual bool Install(uint Flags) override;
	// Uninstall driver
	virtual void Uninstall() override;

	// Start emitting text events
	virtual void StartTextInput() override { }
	// Stop emitting text events
	virtual void StopTextInput() override { }

	// Shows the operating system mouse cursor
	virtual void ShowSystemMouseCursor() override;
	// Hides the operating system mouse cursor
	virtual void HideSystemMouseCursor() override;

	// Update frame
	virtual void OnSystemUpdate(const FStepInfo&) override;

	// Translate an SDL event into input state. Returns true when handled
	bool HandleSDLEvent(const union SDL_Event&);

private:
	// Open a gamepad and claim a device slot for it
	void AddGamepad(uint32 InstanceId);
	// Close a gamepad, clear its state and release its device slot
	void RemoveGamepad(uint32 InstanceId);
	// Adopt any connected gamepad that is not tracked yet
	void ScanGamepads();
	// Returns the device slot for a gamepad instance id, or -1 when it is not tracked
	int FindGamepadSlot(uint32 InstanceId) const;
	// Zero every joystick scan code for a device slot
	void ClearGamepadState(int iDevice);
	// Split a signed axis into its positive and negative scan codes
	void UpdateGamepadAxis(int iDevice, FInputScanCode Positive, FInputScanCode Negative, float32 Value);

private:
	LGamepad m_aGamepads[F_INPUT_MAX_DEVICES];
	uint m_SDLSubSystems = 0;
};
