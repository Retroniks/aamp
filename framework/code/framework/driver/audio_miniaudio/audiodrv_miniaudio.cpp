// ----------------------------------------------------------------
// File: audiodrv_miniaudio.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <sdk/miniaudio/miniaudio_device.h>

#include <framework/base/system/system.h>
#include <framework/base/container/array.h>
#include <framework/base/concurrency/mutex.h>
#include <framework/audio/base/audiodrv.h>
#include <framework/audio/base/mixer/mixer.h>

constexpr int MINIAUDIO_EXCLUSIVE_BIT = F_BIT(16);
constexpr const char* MINIAUDIO_EXCLUSIVE_SUFFIX = " (Exclusive)";

// ----------------------------------------------------------------
// Class:		FAudioDriver_MiniAudio
// Description:	N/A
// ----------------------------------------------------------------
class FAudioDriver_MiniAudio : public FAudioDriver
{
	F_CLASS_DECLARE(FAudioDriver_MiniAudio, FAudioDriver);

public:
	FAudioDriver_MiniAudio();
	virtual ~FAudioDriver_MiniAudio();

	virtual bool Install(const FAudioInitInfo&) override;
	virtual void Uninstall() override;
	virtual void Start() override;
	virtual void Stop() override;
	virtual bool IsStarted() override;
	virtual float32 GetLoad() const override { return 0.0f; }
	virtual FString GetInstalledApi() const override;
	virtual FArray<FAudioApiInfo> EnumerateApi() const override;

	ma_backend GetBackend(const FAudioInitInfo&, bool& bOutExclusive);

private:
	ma_context m_Context;
	ma_device m_Device;
};

F_CLASS_REGISTER_EX(FAudioDriver_MiniAudio, "MiniAudioDrv");

// ----------------------------------------------------------------
// Function:	MiniAudioCallback
// Description:	N/A
// ----------------------------------------------------------------
static void MiniAudioCallback(ma_device* pDevice, void* pOutput, const void* /*pInput*/, ma_uint32 frameCount)
{
	FAudioDriver_MiniAudio* pAudioDrv = (FAudioDriver_MiniAudio*)pDevice->pUserData;
	pAudioDrv->GetMixer().Mix((float32*)pOutput, frameCount, false);
}

// ----------------------------------------------------------------
// Function:	FAudioDriver
// Description:	N/A
// ----------------------------------------------------------------
FAudioDriver_MiniAudio::FAudioDriver_MiniAudio()
{
	FMemory::Zero(m_Context);
	FMemory::Zero(m_Device);
}

// ----------------------------------------------------------------
// Function:	~FAudioDriver
// Description:	N/A
// ----------------------------------------------------------------
FAudioDriver_MiniAudio::~FAudioDriver_MiniAudio()
{
	Uninstall();
}

// ----------------------------------------------------------------
// Function:	Install
// Description:	N/A
// ----------------------------------------------------------------
bool FAudioDriver_MiniAudio::Install(const FAudioInitInfo& InitInfo)
{
	F_ASSERT(InitInfo.m_nChannels == 2);

	// Initialize context
	bool bExclusive = false;
	ma_backend Backend = GetBackend(InitInfo, bExclusive);

	if (ma_context_init(Backend != ma_backend_null ? &Backend : nullptr, Backend != ma_backend_null, nullptr, &m_Context) != MA_SUCCESS)
	{
		FLog::Error("[MiniAudioDrv] ma_context_init failed");
		return false;
	}

	// Initialize device
	ma_device_config DeviceConfig = ma_device_config_init(ma_device_type_playback);
	DeviceConfig.noClip = true;
	DeviceConfig.noFixedSizedCallback = true;
	DeviceConfig.sampleRate = InitInfo.m_SampleRate == F_AUDIO_DEFAULT_RATE ? 0 : InitInfo.m_SampleRate;
	DeviceConfig.playback.format = ma_format_f32;
	DeviceConfig.playback.channels = InitInfo.m_nChannels;
	DeviceConfig.playback.shareMode = bExclusive ? ma_share_mode_exclusive : ma_share_mode_shared;
	DeviceConfig.performanceProfile = ma_performance_profile_low_latency;
	DeviceConfig.dataCallback = &MiniAudioCallback;
	DeviceConfig.pUserData = this;

	if (ma_device_init(&m_Context, &DeviceConfig, &m_Device) != MA_SUCCESS)
	{
		FLog::Error("[MiniAudioDrv] ma_device_init failed");
		return false;
	}

	FLog::Info("[MiniAudioDrv] Installed successfully (Version: %s, API: %s, Sample Rate: %i Hz)", ma_version_string(), ma_get_backend_name(m_Device.pContext->backend), m_Device.sampleRate);

	// Initialize mixer
	m_Mixer.Initialize(DeviceConfig.playback.channels, m_Device.sampleRate);

	return true;
}

// ----------------------------------------------------------------
// Function:	Uninstall
// Description:	N/A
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
// Description:	N/A
// ----------------------------------------------------------------
void FAudioDriver_MiniAudio::Start()
{
	if (!IsStarted())
	{
		// For some reason the OSS implementation behaves different compared to other backends
#ifndef F_PLATFORM_FREEBSD
		m_Mixer.ResetSampleClock();
#endif

		ma_device_start(&m_Device);
	}
}

// ----------------------------------------------------------------
// Function:	Stop
// Description:	N/A
// ----------------------------------------------------------------
void FAudioDriver_MiniAudio::Stop()
{
	ma_device_stop(&m_Device);
}

// ----------------------------------------------------------------
// Function:	IsStarted
// Description:	N/A
// ----------------------------------------------------------------
bool FAudioDriver_MiniAudio::IsStarted()
{
	return ma_device_is_started(&m_Device);
}

// ----------------------------------------------------------------
// Function:	GetInstalledApi
// Description:	N/A
// ----------------------------------------------------------------
FString FAudioDriver_MiniAudio::GetInstalledApi() const
{
	if (ma_device_get_state(&m_Device) == ma_device_state_uninitialized)
		return "";

	FString ApiName = ma_get_backend_name(m_Device.pContext->backend);
	if (m_Device.playback.shareMode == ma_share_mode_exclusive)
		ApiName += MINIAUDIO_EXCLUSIVE_SUFFIX;

	return ApiName;
}

// ----------------------------------------------------------------
// Function:	EnumerateApi
// Description:	N/A
// ----------------------------------------------------------------
FArray<FAudioApiInfo> FAudioDriver_MiniAudio::EnumerateApi() const
{
	size_t nBackends = 0;
	ma_backend aBackends[MA_BACKEND_COUNT];
	ma_get_enabled_backends(aBackends, MA_BACKEND_COUNT, &nBackends);

	FArray<FAudioApiInfo> ApiList;
	ApiList.Reserve(int(nBackends) + 1);

	for (size_t i = 0; i < nBackends; i++)
	{
		FAudioApiInfo ApiInfo;
		ApiInfo.m_Name = ma_get_backend_name(aBackends[i]);
		ApiInfo.m_PlatformApi = aBackends[i];
		ApiList.PushBack(ApiInfo);

#ifdef F_PLATFORM_WINDOWS
		// Add exclusive WASAPI to the list
		if (ApiInfo.m_PlatformApi == ma_backend_wasapi)
		{
			ApiInfo.m_Name += MINIAUDIO_EXCLUSIVE_SUFFIX;
			ApiInfo.m_PlatformApi |= MINIAUDIO_EXCLUSIVE_BIT;
			ApiList.PushBack(ApiInfo);
		}
#endif
	}

	return ApiList;
}

// ----------------------------------------------------------------
// Function:	GetBackend
// Description:	N/A
// ----------------------------------------------------------------
ma_backend FAudioDriver_MiniAudio::GetBackend(const FAudioInitInfo& InitInfo, bool& bOutExclusive)
{
	if (InitInfo.m_PlatformApi != F_AUDIO_DEFAULT_API)
	{
		const int iBackend = InitInfo.m_PlatformApi & (MINIAUDIO_EXCLUSIVE_BIT - 1);

		if (iBackend >= 0 && iBackend < ma_backend_null)
		{
			bOutExclusive = (InitInfo.m_PlatformApi & MINIAUDIO_EXCLUSIVE_BIT) != 0;
			return ma_backend(iBackend);
		}
	}

	bOutExclusive = false;
	return ma_backend_null;
}
