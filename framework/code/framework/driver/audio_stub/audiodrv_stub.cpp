// ----------------------------------------------------------------
// File: audiodrv_stub.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <framework/audio/base/audiodrv.h>

// ----------------------------------------------------------------
// Class:		FAudioDriver_Stub
// Description:	N/A
// ----------------------------------------------------------------
class FAudioDriver_Stub : public FAudioDriver
{
	F_CLASS_DECLARE(FAudioDriver_Stub, FAudioDriver);

public:
	virtual bool Install(const FAudioInitInfo&) override { return true; }
	virtual void Uninstall() override { }
	virtual void Start() override { }
	virtual void Stop() override { }
	virtual bool IsStarted() override { return false; }
	virtual float32 GetLoad() const override { return 0.0f; }
	virtual FString GetInstalledApi() const override { return ""; }
	virtual FArray<FAudioApiInfo> EnumerateApi() const override { return FArray<FAudioApiInfo>(); }
};

F_CLASS_REGISTER_EX(FAudioDriver_Stub, "StubAudioDrv");
