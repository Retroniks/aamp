function Unit:Patch(settings, target, config)
	self:DefaultPatch(settings, target, config)

	settings.cc.defines:Add("MA_NO_WEBAUDIO")
	settings.cc.defines:Add("MA_NO_DSOUND")
	settings.cc.defines:Add("MA_NO_WINMM")
	settings.cc.defines:Add("MA_NO_JACK")
	settings.cc.defines:Add("MA_NO_NULL")
	settings.cc.defines:Add("MA_NO_CUSTOM")

	if platform == "linux" then
		settings.link.libs:Add("dl")
	end	
end

function Unit:PatchLocal(settings, target, config)
	self:DefaultPatchLocal(settings, target, config)

	settings.cc.includes:Add(PathJoin(self.path, "include"))

	SettingsUtil.DisableWarnings(settings)
end

function Unit:Build(settings)
	local src = Collect(PathJoin(self.path, "src/miniaudio.c"))
	local obj = Compile(settings, src)
	local bin = StaticLibrary(settings, self.path, obj)
end