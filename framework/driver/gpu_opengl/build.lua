Unit:Using("../../graphics/gpu")

function Unit:Patch(settings, target, config)
	self:DefaultPatch(settings, target, config)

	if family == "windows" then
		settings.link.libs:Add("opengl32")
	elseif family == "unix" then
		settings.link.libs:Add("X11")
		settings.link.libs:Add("GL")
	end

	settings.cc.defines:Add("F_WITH_GPUDRV_OPENGL=1")
end