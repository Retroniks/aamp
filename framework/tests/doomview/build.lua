Unit:Using("../../base")
Unit:Using("../../app")
Unit:Using("../../driver/base_sdl")
Unit:Using("../../driver/app_sdl")
Unit:Using("../../graphics/raster")

function Unit:Init()
	self.executable = true
	self.postcopy = ""
end

function Unit:Patch(settings)
	self:DefaultPatch(settings)

	if settings.compiler == "cl" then
		--settings.link.flags:Add("/subsystem:windows")
	end
end