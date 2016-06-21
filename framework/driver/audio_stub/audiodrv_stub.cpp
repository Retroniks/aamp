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
	FAudioDriver_Stub() { m_VoiceMixer.Initialize(128, 44100); }
	~FAudioDriver_Stub() { }

	virtual bool Install(FAudioFormat Format, int SuggestedLatency) override { return true; }
	virtual void Uninstall() override { }

	virtual FVoicePool* CreateVoicePool(int nChannels) override { return new FVoicePool(nChannels); }
	virtual bool DestroyVoicePool(FVoicePool* pVoicePool) override { delete pVoicePool; return true; }

	virtual void SetMusic(FMusic*) override { }

	virtual FAudioDriverInfo GetInfo() const override { return FAudioDriverInfo(); }

private:
	FMixer m_VoiceMixer;
};

F_CLASS_REGISTER_EX(FAudioDriver_Stub, "StubAudioDrv");
