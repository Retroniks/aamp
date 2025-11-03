function Unit:PatchLocal(settings, target, config)
	self:DefaultPatchLocal(settings, target, config)

	SettingsUtil.DisableWarnings(settings)
end