Unit:Using("../../audio/base")
Unit:Using("../../sdk/SDL2")

function Unit:Patch(settings)
	self:DefaultPatch(settings)

	settings.cc.defines:Add("F_WITH_AUDIODRV_SDL=1")
end