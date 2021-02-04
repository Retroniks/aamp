function Unit:Patch(settings)
	self:DefaultPatch(settings)

	settings.cc.defines:Add("MA_NO_WEBAUDIO")
	settings.cc.defines:Add("MA_NO_DSOUND")
	settings.cc.defines:Add("MA_NO_WINMM")
	settings.cc.defines:Add("MA_NO_JACK")
	settings.cc.defines:Add("MA_NO_NULL")
	settings.cc.defines:Add("MA_NO_CUSTOM")

	if platform == "linux" then
		settings.link.libs:Add("dl")
	end	

	SettingsUtil.DisableWarnings(settings)
end

function Unit:Build()
	local src = Collect(PathJoin(self.path, "miniaudio_unit.c"))
	local obj = Compile(self.settings, src)
	local bin = StaticLibrary(self.settings, self.targetname, obj)
end