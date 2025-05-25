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

BuildSystem:AddOption("no_rcedit")

function Unit:Init()
	self.executable = true
	self.target_name = "aamp"
	self.working_directory = "../../data/"
end

function Unit:Patch(settings, target, config)
	self:DefaultPatch(settings, target, config)

	if settings.compiler == "cl" then
		settings.link.flags:Add("/subsystem:windows")
	end
end

function Unit:PostBuild(output)
	if self.executable and self.post_copy ~= nil and not BuildSystem:HasOption("no_post_copy") then
		for _,postcopy in ipairs(self.post_copy) do
			local dest = PathJoin(postcopy, PathFilename(output))

			if family == "windows" and not BuildSystem:HasOption("no_rcedit") then
				local command_path = PathJoin(PathUtil.ModulePath(), "source/bin/wincopy.bat")
				AddJob(
					dest,
					"copy " .. output .. " -> " .. dest,
					PathUtil.ToWindows(command_path .. " " .. output .. " " .. PathDir(dest) .. " " .. dest),
					output
				)
			else
				CopyFile(dest, output)
			end
		end
	end
end