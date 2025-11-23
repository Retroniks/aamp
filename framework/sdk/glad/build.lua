function Unit:Patch(settings, target, config)
	self:DefaultPatch(settings, target, config)

	settings.cc.includes:Add(PathJoin(self.path, "glad_4.6/include"))
end

function Unit:PatchLocal(settings, target, config)
	SettingsUtil.DisableWarnings(settings)
end