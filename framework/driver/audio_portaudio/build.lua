Unit:Using("../../audio/base")
Unit:Using("../../sdk/portaudio")

function Unit:Patch(settings)
	self:DefaultPatch(settings)

	settings.cc.defines:Add("F_WITH_AUDIODRV_PORTAUDIO=1")
end