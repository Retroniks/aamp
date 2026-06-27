Unit:Using("../../graphics/gpu")
Unit:Using("../../../../sdk/SDL3")
Unit:Using("../../../../sdk/SDL3_shadercross")

function Unit:Patch(settings, target, config)
	self:DefaultPatch(settings, target, config)

	settings.cc.defines:Add("F_WITH_GPUDRV_SDL=1")
end