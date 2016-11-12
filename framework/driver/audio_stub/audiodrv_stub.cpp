// ----------------------------------------------------------------
// File: audiodrv_stub.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include <framework/audio/audiodrv.h>
#include <framework/audio/mixer/mixer.h>

// ----------------------------------------------------------------
// Class:		FAudioDriver_Stub
// Description: N/A
// ----------------------------------------------------------------
class FAudioDriver_Stub : public FAudioDriver
{
	F_CLASS_DECLARE(FAudioDriver_Stub, FAudioDriver);

public:
	virtual bool Install(FAudioFormat Format) override { return true; }
	virtual void Uninstall() override { }
	virtual void Start() override { }
	virtual void Stop() override { }
	virtual bool IsStopped() const override { return false; }
	virtual FMixer& GetMixer() override { return m_Mixer; }
	virtual fp32 GetLoad() const override { return 0.0f; }
	virtual FAudioDriverInfo GetInfo() const override { return FAudioDriverInfo(); }

private:
	FMixer m_Mixer;
};

F_CLASS_REGISTER_EX(FAudioDriver_Stub, "StubAudioDrv");
