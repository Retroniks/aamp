function Unit:Init()
	self:DefaultInit()
	self.static_library = (family == "windows")
end

function Unit:PatchLocal(settings)
	self:DefaultPatchLocal(settings)

	if family == "windows" then
		SettingsUtil.DisableWarnings(settings)

		settings.cc.defines:Add("PA_USE_DS=0")
		settings.cc.defines:Add("PA_USE_WMME=0")
		settings.cc.defines:Add("PA_USE_WDMKS=0")
		settings.cc.defines:Add("PA_USE_WASAPI=1")

		settings.cc.includes:Add(PathJoin(self.path, "include"))
		settings.cc.includes:Add(PathJoin(self.path, "src/common"))
		settings.cc.includes:Add(PathJoin(self.path, "src/os/win"))
	end
end

function Unit:Patch(settings)
	if family == "windows" then
		self:DefaultPatch(settings)
		settings.cc.includes:Add(self.path)
	elseif family == "unix" then
		settings.link.libs:Add("portaudio")
	end
end

function Unit:Build()
	local src = Collect(PathJoin(self.path, "portaudio_*.c"))
	local obj = Compile(self.settings, src)
	local bin = StaticLibrary(self.settings, self.targetname, obj)
end