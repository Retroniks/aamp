Unit:Using("../../graphics/gpu")

function Unit:Patch(settings, target, config)
	self:DefaultPatch(settings, target, config)

	settings.cc.defines:Add("F_WITH_GPUDRV_STUB=1")
end