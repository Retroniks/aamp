function Unit:PatchLocal(settings)
	self:DefaultPatchLocal(settings)

	if family == "windows" then
		SettingsUtil.DisableWarnings(settings)

		-- include paths
		settings.cc.includes:Add(PathJoin(self.path, "."))
		settings.cc.includes:Add(PathJoin(self.path, "common/."))

		-- platform specific settings
		settings.cc.defines:Add("PA_USE_DS=0")
		settings.cc.defines:Add("PA_USE_WMME=0")
		settings.cc.defines:Add("PA_USE_WDMKS=0")
		settings.cc.defines:Add("PA_USE_WASAPI=1")
		settings.cc.includes:Add(PathJoin(self.path, "os/win"))
	end
end

function Unit:Patch(settings)
	if platform == "windows" then
		self:DefaultPatch(settings)
	elseif platform == "linux" then
		settings.link.libs:Add("portaudio")
	end
end

function Unit:Build()
	if family == "windows" then
		local src = Collect(PathJoin(self.path, "portaudio_batch*.c"))
		local obj = Compile(self.settings, src)
		local bin = StaticLibrary(self.settings, self.targetname, obj)
	end
end