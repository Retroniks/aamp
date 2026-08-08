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

// ----------------------------------------------------------------
// Class:		FGpuBuffer_Stub
// Description:	Dummy implementation
// ----------------------------------------------------------------
class FGpuBuffer_Stub : public FGpuBuffer
{
public:
	FGpuBuffer_Stub(const FGpuBufferDesc& Desc)
	{
		m_Usage = Desc.m_Usage;
		m_Hint = Desc.m_Hint;
		m_Size = Desc.m_Size;
	}
};

// ----------------------------------------------------------------
// Class:		FGpuTransferBuffer_Stub
// Description:	Dummy implementation
// ----------------------------------------------------------------
class FGpuTransferBuffer_Stub : public FGpuTransferBuffer
{
public:
	FGpuTransferBuffer_Stub(const FGpuTransferBufferDesc& Desc)
	{
		m_Usage = Desc.m_Usage;
		m_Size = Desc.m_Size;
	}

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
	FGpuTexture_Stub(const FGpuTextureDesc& Desc) : FGpuTexture(Desc) {}
};

// ----------------------------------------------------------------
// Class:		FGpuTransferManager_Stub
// Description:	Dummy implementation
// ----------------------------------------------------------------
class FGpuTransferManager_Stub : public FGpuTransferManager
{
	virtual void UploadBufferData(FGpuBuffer*, const void*, size_t, size_t, bool) override final { }
	virtual void UploadTextureData(FGpuTexture*, const void*, int, int) override final { }
	virtual void UploadTextureSubData(FGpuTexture*, const void*, int, int, int, int, int, int, int) override final { }
};

// ----------------------------------------------------------------
// Class:		FGpuContext_Stub
// Description:	Dummy implementation
// ----------------------------------------------------------------
class FGpuContext_Stub : public FGpuContext
{
	F_CLASS_DECLARE(FGpuContext_Stub, FGpuContext);

public:
	virtual bool Create(FWindow*, const FWindowGpuContextInfo&) override final { m_pTransferManager = new FGpuTransferManager_Stub; return true; }
	virtual void Destroy() override final { delete m_pTransferManager; m_pTransferManager = nullptr; }
	virtual void Activate() override final { }
	virtual void Deactivate() override final { }

	virtual void StageShaderBinary(FGpuShaderBinary&&) override final { }
	virtual void CommitShaderBinaries() override final { }

	virtual void StartPipelineRecord() override final { }
	virtual FGpuPipelineRecord StopPipelineRecord() override final { return FGpuPipelineRecord(this); }
	virtual void ReplayPipelines(const FGpuPipelineRecord&) override final { }

	virtual void Dispatch(FGpuCommandBufferDesc&) override final { }
	virtual void WaitForGpuIdle() override final { }
	virtual FGpuFence* DispatchAndFence(FGpuCommandBufferDesc& Buffer) override final { Dispatch(Buffer); return nullptr; }

	virtual FGpuBuffer* CreateBuffer(const FGpuBufferDesc& Desc) override final { return new FGpuBuffer_Stub(Desc); }
	virtual FGpuTransferBuffer* CreateTransferBuffer(const FGpuTransferBufferDesc& Desc) override final { return new FGpuTransferBuffer_Stub(Desc); }
	virtual FGpuTexture* CreateTexture(const FGpuTextureDesc& Desc) override final { return new FGpuTexture_Stub(Desc); }
	virtual FGpuSampler* CreateSampler(const FGpuSamplerDesc&) override final { return new FGpuSampler_Stub; }
	virtual void Delete(FGpuResource* pResource) override final { FGpuResource::Destroy(pResource); }

	virtual void OnWindowResize(FWindow*) override final { }

	virtual ivec2 GetBackbufferSize() const override final { return ivec2(1280, 720); }
	virtual const FGpuInfo& GetInfo() const override final { static const FGpuInfo Info{ "Stub", "Stub" }; return Info; }
	virtual const FGpuCapabilities& GetCapabilities() const override final { static FGpuCapabilities Caps{}; return Caps; }
	virtual const FGpuTransforms& GetTransforms() const override final { static FGpuTransforms Transforms{}; return Transforms; }
	virtual const FGpuContextStats& GetStatistics() const override final { static FGpuContextStats Stat{}; return Stat; }
	virtual uint64 GetLastSubmittedId() const override final { return 0; }
	virtual uint64 GetLastCompletedId() const override final { return 0; }
};

F_CLASS_REGISTER_EX(FGpuContext_Stub, "StubGpuDrv");
