// ----------------------------------------------------------------
// File: subsystem.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/class.h>

class FSystem;
class FStepInfo;
struct FSystemMessage;

// ----------------------------------------------------------------
// Class:		FSubsystem
// Description:	Subsystem base class
// ----------------------------------------------------------------
class FSubsystem : public FClass
{
	F_CLASS_DECLARE(FSubsystem, FClass);

public:
	FSubsystem();
	~FSubsystem();

	// System message
	virtual void OnSystemMessage(const FSystemMessage&) pure;
	// Update frame
	virtual void OnSystemUpdate(const FStepInfo&) { }
	// Returns the system instance
	FSystem& GetSystem() { return *m_pSystem; }
	// Returns the system instance
	const FSystem& GetSystem() const { return *m_pSystem; }

private:
	FSystem* const m_pSystem;
};
