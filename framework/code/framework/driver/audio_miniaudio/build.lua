Unit:Using("../../audio/base")
Unit:Using("../../../../sdk/miniaudio")

function Unit:Patch(settings, target, config)
	self:DefaultPatch(settings, target, config)

	settings.cc.defines:Add("F_WITH_AUDIODRV_MINIAUDIO=1")
end