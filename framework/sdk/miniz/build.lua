function Unit:PatchLocal(settings, target, config)
	self:DefaultPatchLocal(settings, target, config)

	settings.cc.includes:Add(PathJoin(self.path, "include"))

	if platform == "linux" then
		settings.cc.defines:Add("_LARGEFILE_SOURCE") -- enable fseeko / ftello under -std=c17 and glibc
	end

	SettingsUtil.DisableWarnings(settings)
end