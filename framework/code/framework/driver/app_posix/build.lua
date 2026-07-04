function Unit:PatchLocal(settings, target, config)
	self:DefaultPatchLocal(settings, target, config)

	settings.cc.includes:Add(PathJoin(self.path, "../../."))
	settings.cc.includes:Add(PathJoin(self.path, "../../../."))
	settings.cc.includes:Add(PathJoin(self.path, "../../../../."))
end
