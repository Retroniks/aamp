Unit:Using("../../audio/base")
Unit:Using("../../sdk/miniaudio")

function Unit:Patch(settings)
	self:DefaultPatch(settings)

	settings.cc.defines:Add("F_WITH_AUDIODRV_MINIAUDIO=1")
end