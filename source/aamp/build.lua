Unit:Using("../framework/app")
Unit:Using("../framework/base")
Unit:Using("../framework/audio")
Unit:Using("../framework/terminal")
Unit:Using("../framework/drv/audio_portaudio")
Unit:Using("../framework/drv/input_winconsole")
Unit:Using("../framework/drv/input_nixconsole")

function Unit:Init()
	self.static_library = false
	self.executable = true
	self.postcopy = "workspace"
end

function Unit:Patch(settings)
	self:DefaultPatch(settings)

	if settings.compiler == "cl" then
		settings.link.flags:Add("/subsystem:console")
	end
end