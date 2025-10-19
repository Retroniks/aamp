Unit:Using("../../app")
Unit:Using("../../graphics/gpu")
Unit:Using("../../sdk/SDL3")

function Unit:Patch(settings, target, config)
	self:DefaultPatch(settings, target, config)

	settings.cc.defines:Add("F_WITH_INPUTDRV_SDL=1")

	if settings.compiler == "cl" or settings.compiler == "clang-cl" then
		settings.link.flags:Add("/subsystem:windows")
	end
end