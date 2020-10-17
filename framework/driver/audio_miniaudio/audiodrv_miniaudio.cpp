// ----------------------------------------------------------------
// File: audiodrv_miniaudio.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#define MINIAUDIO_IMPLEMENTATION
#include <sdk/miniaudio/miniaudio.h>
#include <framework/base/system/system.h>
#include <framework/base/container/array.h>
#include <framework/base/concurrency/mutex.h>
#include <framework/audio/base/audiodrv.h>
#include <framework/audio/base/mixer/mixer.h>

// ----------------------------------------------------------------
// Class:		FAudioDriver_MiniAudio
// Description: N/A
// ----------------------------------------------------------------
class FAudioDriver_MiniAudio : public FAudioDriver
{
	F_CLASS_DECLARE(FAudioDriver_MiniAudio, FAudioDriver);

public:
	FAudioDriver_MiniAudio();
	virtual ~FAudioDriver_MiniAudio();

	virtual bool Install(FAudioFormat Format) override;
	virtual void Uninstall() override;
	virtual void Start() override;
	virtual void Stop() override;
	virtual bool IsStarted() override;
	virtual FMixer& GetMixer() override { return m_Mixer; }
	virtual fp32 GetLoad() const override { return 0.0f; }
	virtual FAudioDriverInfo GetInfo() const override;

	void MixCallback(fp32* pOutput, uint nFrames);

private:
	FMixer m_Mixer;
	FAudioFormat m_Format;

	ma_device m_Device;
};

F_CLASS_REGISTER_EX(FAudioDriver_MiniAudio, "MiniAudioDrv");

// ----------------------------------------------------------------
// Function:	MiniAudioCallback
// Description: N/A
// ----------------------------------------------------------------
static void MiniAudioCallback(ma_device* pDevice, void* pOutput, const void* pInput, ma_uint32 frameCount)
{
	FAudioDriver_MiniAudio* pAudioDrv = (FAudioDriver_MiniAudio*)pDevice->pUserData;
	pAudioDrv->MixCallback((fp32*)pOutput, frameCount);
}

// ----------------------------------------------------------------
// Function:	FAudioDriver
// Description: N/A
// ----------------------------------------------------------------
FAudioDriver_MiniAudio::FAudioDriver_MiniAudio()
{
}

// ----------------------------------------------------------------
// Function:	~FAudioDriver
// Description: N/A
// ----------------------------------------------------------------
FAudioDriver_MiniAudio::~FAudioDriver_MiniAudio()
{
	Uninstall();
}

// ----------------------------------------------------------------
// Function:	Install
// Description: N/A
// ----------------------------------------------------------------
bool FAudioDriver_MiniAudio::Install(FAudioFormat Format)
{
	F_ASSERT_MSG(Format == FAudioFormat::STEREO, "Only stereo format are supported.");

	m_Format = Format;

	ma_device_config DeviceConfig = ma_device_config_init(ma_device_type_playback);
	DeviceConfig.sampleRate = 0;
	DeviceConfig.noClip = true;
	DeviceConfig.noPreZeroedOutputBuffer = true;
	DeviceConfig.playback.format = ma_format_f32;
	DeviceConfig.playback.channels = 2;
	DeviceConfig.dataCallback = &MiniAudioCallback;
	DeviceConfig.pUserData = this;

	if (ma_device_init(NULL, &DeviceConfig, &m_Device) != MA_SUCCESS)
	{
		FLog::Error("[MiniAudioDrv] ma_device_init failed");
		return false;
	}

	// Initialize mixer
	m_Mixer.Initialize(DeviceConfig.playback.channels, m_Device.sampleRate);

	return true;
}

// ----------------------------------------------------------------
// Function:	Uninstall
// Description: N/A
// ----------------------------------------------------------------
void FAudioDriver_MiniAudio::Uninstall()
{
	ma_device_stop(&m_Device);
	ma_device_uninit(&m_Device);
}

// ----------------------------------------------------------------
// Function:	Start
// Description: N/A
// ----------------------------------------------------------------
void FAudioDriver_MiniAudio::Start()
{
	ma_device_start(&m_Device);
}

// ----------------------------------------------------------------
// Function:	Stop
// Description: N/A
// ----------------------------------------------------------------
void FAudioDriver_MiniAudio::Stop()
{
	ma_device_stop(&m_Device);
}

// ----------------------------------------------------------------
// Function:	IsStarted
// Description: N/A
// ----------------------------------------------------------------
bool FAudioDriver_MiniAudio::IsStarted()
{
	return ma_device_is_started(&m_Device);
}

// ----------------------------------------------------------------
// Function:	MixCallback
// Description: N/A
// ----------------------------------------------------------------
void FAudioDriver_MiniAudio::MixCallback(fp32* pOutput, uint nFrames)
{
	m_Mixer.Mix(pOutput, nFrames);
}

// ----------------------------------------------------------------
// Function:	GetInfo
// Description: N/A
// ----------------------------------------------------------------
FAudioDriverInfo FAudioDriver_MiniAudio::GetInfo() const
{
	FAudioDriverInfo Info;
	Info.m_Format = m_Format;
	Info.m_SampleRate = m_Mixer.GetSampleRate();
	return Info;
}
