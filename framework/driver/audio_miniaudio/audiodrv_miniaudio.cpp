// ----------------------------------------------------------------
// File: audiodrv_miniaudio.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#define MA_NO_DECODING
#define MA_NO_ENCODING
#define MA_NO_GENERATION
#define MA_NO_WINMM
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

	virtual bool Install(const LInitInfo&) override;
	virtual void Uninstall() override;
	virtual void Start() override;
	virtual void Stop() override;
	virtual bool IsStarted() override;
	virtual fp32 GetLoad() const override { return 0.0f; }
	virtual LPlatformInfo GetPlatformInfo() const override;

	ma_backend GetBackend(const LInitInfo&);

private:
	ma_context m_Context;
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
	pAudioDrv->GetMixer().Mix((fp32*)pOutput, frameCount, false);
}

// ----------------------------------------------------------------
// Function:	FAudioDriver
// Description: N/A
// ----------------------------------------------------------------
FAudioDriver_MiniAudio::FAudioDriver_MiniAudio()
{
	FMemory::Zero(m_Context);
	FMemory::Zero(m_Device);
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
bool FAudioDriver_MiniAudio::Install(const LInitInfo& InitInfo)
{
	F_ASSERT(InitInfo.nChannels == 2);

	// Initialize context
	ma_backend Backend = GetBackend(InitInfo);
	if (ma_context_init(Backend != ma_backend_null ? &Backend : nullptr, Backend != ma_backend_null, nullptr, &m_Context) != MA_SUCCESS)
	{
		FLog::Error("[MiniAudioDrv] ma_context_init failed");
		return false;
	}

	// Initialize device
	ma_device_config DeviceConfig = ma_device_config_init(ma_device_type_playback);
	DeviceConfig.noClip = true;
	DeviceConfig.sampleRate = 0;
	DeviceConfig.playback.format = ma_format_f32;
	DeviceConfig.playback.channels = InitInfo.nChannels;
	DeviceConfig.dataCallback = &MiniAudioCallback;
	DeviceConfig.pUserData = this;

	if (ma_device_init(&m_Context, &DeviceConfig, &m_Device) != MA_SUCCESS)
	{
		FLog::Error("[MiniAudioDrv] ma_device_init failed");
		return false;
	}

	FLog::Info("[MiniAudioDrv] Installed successfully (Backend: %s, Sample Rate: %i Hz)", ma_get_backend_name(m_Device.pContext->backend), m_Device.sampleRate);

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

	FMemory::Zero(m_Context);
	FMemory::Zero(m_Device);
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
// Class:		GetDeviceInfo
// Description: N/A
// ----------------------------------------------------------------
FAudioDriver::LPlatformInfo FAudioDriver_MiniAudio::GetPlatformInfo() const
{
	FAudioDriver::LPlatformInfo Info;

#ifdef MA_HAS_WASAPI
	Info.m_SupportedAPIs.PushBack(ma_get_backend_name(ma_backend_wasapi));
#endif
#ifdef MA_HAS_DSOUND
	Info.m_SupportedAPIs.PushBack(ma_get_backend_name(ma_backend_dsound));
#endif
#ifdef MA_HAS_WINMM
	Info.m_SupportedAPIs.PushBack(ma_get_backend_name(ma_backend_winmm));
#endif
#ifdef MA_HAS_ALSA
	Info.m_SupportedAPIs.PushBack(ma_get_backend_name(ma_backend_alsa));
#endif
#ifdef MA_HAS_PULSEAUDIO
	Info.m_SupportedAPIs.PushBack(ma_get_backend_name(ma_backend_pulseaudio));
#endif

	return Info;
}

// ----------------------------------------------------------------
// Class:		GetBackend
// Description: N/A
// ----------------------------------------------------------------
ma_backend FAudioDriver_MiniAudio::GetBackend(const LInitInfo& InitInfo)
{
	if (!InitInfo.m_PlatformAPI.IsEmpty())
	{
		for (int i = 0; i < ma_backend_null; i++)
		{
			if (InitInfo.m_PlatformAPI == ma_get_backend_name(ma_backend(i)))
				return ma_backend(i);
		}
	}

	return ma_backend_null;
}
