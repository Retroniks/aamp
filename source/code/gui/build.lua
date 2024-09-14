Unit:Using("../common")
Unit:Using("../../../framework/ui")
Unit:Using("../../../framework/app")
Unit:Using("../../../framework/graphics/renderer")
Unit:Using("../../../framework/driver/base_sdl")
Unit:Using("../../../framework/driver/app_sdl")
Unit:Using("../../../framework/driver/input_stub")
Unit:Using("../../../framework/driver/input_sdl")
Unit:Using("../../../framework/driver/gpu_stub")
Unit:Using("../../../framework/driver/gpu_opengl_sdl")
Unit:Using("../../../framework/driver/audio_stub")
Unit:Using("../../../framework/driver/audio_sdl")
Unit:Using("../../../framework/driver/audio_miniaudio")
Unit:Using("../../../framework/driver/audio_portaudio")

function Unit:Init()
	self.executable = true
	self.targetname = "aamp"
	self.postcopy = "workspace"
end

function Unit:Patch(settings)
	self:DefaultPatch(settings)

	if settings.compiler == "cl" then
		settings.link.flags:Add("/subsystem:windows")
	end
end

function Unit:PostBuild(output)
	if self.postcopy ~= nil and ScriptArgs["nopostcopy"] ~= "1" then
		local dest = PathJoin(PathJoin(_bam_path, self.postcopy), PathFilename(output))

		if family == "windows" and ScriptArgs["norcedit"] ~= "1" then
			local command_path = PathJoin(ModulePath(), "source/bin/wincopy.bat")
			AddJob(
				dest,
				"copy " .. output .. " -> " .. dest,
				WinPath(command_path .. " " .. output .. " " .. PathDir(dest) .. " " .. dest),
				output
			)
		else
			CopyFile(dest, output)
		end
	end
end