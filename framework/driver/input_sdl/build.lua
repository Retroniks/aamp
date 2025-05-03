Unit:Using("../../sdk/SDL3")
Unit:Using("../../input")

function Unit:Patch(settings, target, config)
	self:DefaultPatch(settings, target, config)

	settings.cc.defines:Add("F_WITH_INPUTDRV_SDL=1")
end