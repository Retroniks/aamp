Unit:Using("../../sdk/SDL3")
Unit:Using("../../input")

function Unit:Patch(settings)
	self:DefaultPatch(settings)

	settings.cc.defines:Add("F_WITH_INPUTDRV_SDL=1")
end