function Unit:PatchLocal(settings, target, config)
	self:DefaultPatchLocal(settings, target, config)

	settings.cc.includes:Add(PathJoin(self.path, "include"))

	SettingsUtil.DisableWarnings(settings)
end