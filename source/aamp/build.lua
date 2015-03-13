Unit:Using("../framework/app")
Unit:Using("../framework/base")
Unit:Using("../framework/audio")
Unit:Using("../framework/terminal")
Unit:Using("../framework/driver/audio_portaudio")
Unit:Using("../framework/driver/input_winconsole")
Unit:Using("../framework/driver/input_nixconsole")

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