Unit:Using("../common")
Unit:Using("../../../framework/code/framework/driver/base_std")
Unit:Using("../../../framework/code/framework/driver/audio_miniaudio")
Unit:Using("../../../framework/code/framework/driver/consoleapp_win")
Unit:Using("../../../framework/code/framework/driver/consoleapp_posix")

function Unit:Init()
	self.executable = true
	self.target_name = "aamp-cli"
	self.subsystem = "console"
	self.working_directory = "../../../"
	self.rc_files = { "aamp-cli.rc" }
	--self.post_copy = { "exe/" }
end

function Unit:Patch(settings, target, config)
	self:DefaultPatch(settings, target, config)

	if settings.compiler == "cl" or settings.compiler == "clang-cl" then
		settings.link.flags:Add("/subsystem:console")
	end
end
