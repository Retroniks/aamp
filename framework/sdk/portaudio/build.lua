function Unit:PatchLocal(settings)
	self:DefaultPatchLocal(settings)

	SettingsUtil.DisableWarnings(settings)

	-- include paths
	settings.cc.includes:Add(PathJoin(self.path, "."))
	settings.cc.includes:Add(PathJoin(self.path, "common/."))

	-- platform specific settings
	if family == "windows" then
		settings.cc.defines:Add("PA_USE_DS=0")
		settings.cc.defines:Add("PA_USE_WMME=0")
		settings.cc.defines:Add("PA_USE_WDMKS=0")
		settings.cc.defines:Add("PA_USE_WASAPI=1")
		settings.cc.includes:Add(PathJoin(self.path, "os/win"))
	elseif platform == "freebsd" then
		settings.cc.defines:Add("PA_USE_OSS=1")
		settings.cc.defines:Add("HAVE_SYS_SOUNDCARD_H")
		settings.cc.includes:Add(PathJoin(self.path, "os/unix"))
	elseif platform == "linux" then
		settings.cc.defines:Add("PA_USE_ALSA=1")
		settings.cc.includes:Add(PathJoin(self.path, "os/unix"))
		settings.link.libs:Add("asound")
	end
end

function Unit:Patch(settings)
	self:DefaultPatch(settings)

	if platform == "linux" then
		settings.link.libs:Add("asound")
	end
end

function Unit:Build()
	local src = Collect(PathJoin(self.path, "portaudio_batch*.c"))
	local obj = Compile(self.settings, src)
	local bin = StaticLibrary(self.settings, self.targetname, obj)
end