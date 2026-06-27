Unit:Using("../gpu")
Unit:Using("../../../../sdk/glslang")
Unit:Using("../../../../sdk/SPIRV-Cross")

function Unit:Patch(settings, target, config)
	self:DefaultPatch(settings, target, config)

	settings.cc.defines:Add("F_WITH_GPU_TOOLS=1")
end