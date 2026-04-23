Unit:Using("../common")
Unit:Using("../../../framework/driver/base_c++11")
Unit:Using("../../../framework/driver/audio_miniaudio")
Unit:Using("../../../framework/driver/consoleapp_win")
Unit:Using("../../../framework/driver/consoleapp_posix")

function Unit:Init()
	self.executable = true
	self.target_name = "aamp-cli"
	self.working_directory = "../../../"
	--self.post_copy = { "exe/" }
end

function Unit:Patch(settings, target, config)
	self:DefaultPatch(settings, target, config)

	if settings.compiler == "cl" or settings.compiler == "clang-cl" then
		settings.link.flags:Add("/subsystem:console")
	end
end