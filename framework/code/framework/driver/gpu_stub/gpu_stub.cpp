// ----------------------------------------------------------------
// File: gpu_stub.cpp
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#include <framework/graphics/gpu/gpu_context.h>
#include <framework/graphics/gpu/gpu_buffer.h>
#include <framework/graphics/gpu/gpu_pipelinerecord.h>
#include <framework/graphics/gpu/gpu_sampler.h>
#include <framework/graphics/gpu/gpu_texture.h>
#include <framework/graphics/gpu/gpu_transfer.h>
#include <framework/graphics/gpu/gpu_resourcemanager.h>
#include <framework/base/container/array.h>
#include "gpu_stub_config.h"

// ----------------------------------------------------------------
// Class:		FGpuBuffer_Stub
// Description:	Dummy implementation
// ----------------------------------------------------------------
class FGpuBuffer_Stub : public FGpuBuffer
{
public:
	FGpuBuffer_Stub(const FGpuBufferDesc& Desc);
};

// ----------------------------------------------------------------
// Function:	FGpuBuffer_Stub
// Description:	N/A
// ----------------------------------------------------------------
FGpuBuffer_Stub::FGpuBuffer_Stub(const FGpuBufferDesc& Desc) : FGpuBuffer(Desc)
{
	if (Desc.m_bFreeData && Desc.m_pData != nullptr)
		delete[] static_cast<const uint8*>(Desc.m_pData);
}

// ----------------------------------------------------------------
// Class:		FGpuTransferBuffer_Stub
// Description:	Dummy implementation
// ----------------------------------------------------------------
class FGpuTransferBuffer_Stub : public FGpuTransferBuffer
{
public:
	FGpuTransferBuffer_Stub(const FGpuTransferBufferDesc& Desc) : FGpuTransferBuffer(Desc) { }

private:
	virtual void* Map(bool /*bInvalidate*/) override final { return nullptr; }
	virtual void Unmap() override final { }
};

// ----------------------------------------------------------------
// Class:		FGpuSampler_Stub
// Description:	Dummy implementation
// ----------------------------------------------------------------
class FGpuSampler_Stub : public FGpuSampler
{
};

// ----------------------------------------------------------------
// Class:		FGpuTexture_Stub
// Description:	Dummy implementation
// ----------------------------------------------------------------
class FGpuTexture_Stub : public FGpuTexture
{
public:
	FGpuTexture_Stub(const FGpuTextureDesc& Desc);
};

// ----------------------------------------------------------------
// Function:	FGpuTexture_Stub
// Description:	N/A
// ----------------------------------------------------------------
FGpuTexture_Stub::FGpuTexture_Stub(const FGpuTextureDesc& Desc) : FGpuTexture(Desc)
{
	if (Desc.m_bFreeData)
	{
		for (const void* pData : Desc.m_aData)
			delete[] static_cast<const uint8*>(pData);
	}
}

// ----------------------------------------------------------------
// Class:		FGpuTransferManager_Stub
// Description:	Dummy implementation
// ----------------------------------------------------------------
class FGpuTransferManager_Stub : public FGpuTransferManager
{
public:
	virtual void UploadBufferData(FGpuBuffer*, const void*, size_t, size_t, bool) override final { }
	virtual void UploadTextureData(FGpuTexture*, const void*, int, int) override final { }
	virtual void UploadTextureSubData(FGpuTexture*, const void*, int, int, int, int, int, int, int) override final { }

	virtual void QueueInitialBuffer(FGpuBuffer* pBuffer) override final { m_Completed.PushBack(pBuffer); }
	virtual void QueueInitialTexture(FGpuTexture* pTexture) override final { m_Completed.PushBack(pTexture); }
	virtual void SubmitInitialResources() override final { }
	virtual void PollCompletedInitialResources(FArray<FGpuNativeResource*>& rCompleted) override final { rCompleted.Append(m_Completed); m_Completed.Clear(); }
	virtual void DrainInitialResources() override final { }

private:
	FArray<FGpuNativeResource*> m_Completed;
};

// ----------------------------------------------------------------
// Class:		FGpuContext_Stub
// Description:	Dummy implementation
// ----------------------------------------------------------------
class FGpuContext_Stub : public FGpuContext
{
	F_CLASS_DECLARE(FGpuContext_Stub, FGpuContext);

public:
	FGpuContext_Stub() = default;

	virtual bool Create(FWindow*, const FWindowGpuContextInfo&) override final
	{
		F_ASSERT(m_ResourceManager == nullptr);
		m_ResourceManager.Reset(new FGpuResourceManager(this, F_STUB_RESOURCE_MANAGER_CONFIG));
		m_TransferManager.Reset(new FGpuTransferManager_Stub);

		return true;
	}

	virtual void Destroy() override final { m_ResourceManager.Reset(); m_TransferManager.Reset(); }
	virtual void Activate() override final { }
	virtual void Deactivate() override final { }

	virtual void StageShaderBinary(FGpuShaderBinary&&) override final { }
	virtual void CommitShaderBinaries() override final { }

	virtual void StartPipelineRecord() override final { }
	virtual FGpuPipelineRecord StopPipelineRecord() override final { return FGpuPipelineRecord(this); }
	virtual void ReplayPipelines(const FGpuPipelineRecord&) override final { }

	// The stub has no frame boundary to observe, so the budget is refreshed on every dispatch
	virtual void Dispatch(FGpuCommandBufferDesc&) override final { m_ResourceManager->Process(); m_ResourceManager->ResetFrameBudget(); }
	virtual void WaitForGpuIdle() override final { }
	virtual FGpuFence* DispatchAndFence(FGpuCommandBufferDesc& Buffer) override final { Dispatch(Buffer); return nullptr; }

	virtual FGpuBuffer* CreateBuffer(const FGpuBufferDesc& Desc) override final
	{
		if (Desc.m_CreateMode == FGpuResourceCreateMode::QUEUED && FGpuResourceManager::CanQueue(Desc))
			return m_ResourceManager->CreateBuffer(Desc);

		return new FGpuBuffer_Stub(Desc);
	}
	virtual FGpuTransferBuffer* CreateTransferBuffer(const FGpuTransferBufferDesc& Desc) override final { return new FGpuTransferBuffer_Stub(Desc); }
	virtual FGpuTexture* CreateTexture(const FGpuTextureDesc& Desc) override final
	{
		if (Desc.m_CreateMode == FGpuResourceCreateMode::QUEUED && FGpuResourceManager::CanQueue(Desc))
			return m_ResourceManager->CreateTexture(Desc);

		return new FGpuTexture_Stub(Desc);
	}
	virtual FGpuSampler* CreateSampler(const FGpuSamplerDesc&) override final { return new FGpuSampler_Stub; }
	virtual void Delete(FGpuResource* pResource) override final
	{
		if (!F_VERIFY_MSG(m_ResourceManager != nullptr, "GPU resource released after context destruction"))
			return;

		FGpuResource::Destroy(pResource);
	}

	virtual void SetSwapInterval(FGpuSwapInterval Interval) override final { m_SwapInterval = Interval; }
	virtual FGpuSwapInterval GetSwapInterval() const override final { return m_SwapInterval; }

	virtual void OnWindowResize(FWindow*) override final { }

	virtual ivec2 GetBackbufferSize() const override final { return ivec2(1280, 720); }
	virtual const FGpuInfo& GetInfo() const override final { static const FGpuInfo Info{ "Stub", "Stub", "Stub" }; return Info; }
	virtual const FGpuCapabilities& GetCapabilities() const override final { static FGpuCapabilities Caps{}; return Caps; }
	virtual const FGpuTransforms& GetTransforms() const override final { static FGpuTransforms Transforms{}; return Transforms; }
	virtual const FGpuContextStats& GetStatistics() const override final { static FGpuContextStats Stat{}; return Stat; }
	virtual uint64 GetLastSubmittedId() const override final { return 0; }
	virtual uint64 GetLastCompletedId() const override final { return 0; }

private:
	FGpuSwapInterval m_SwapInterval = FGpuSwapInterval::VSYNC;
};

F_CLASS_REGISTER_EX(FGpuContext_Stub, "StubGpuDrv");
