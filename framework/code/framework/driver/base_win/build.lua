function Unit:Patch(settings, target, config)
	self:DefaultPatch(settings, target, config)

	settings.cc.includes:Add(PathJoin(self.path, "../../."))
	settings.cc.includes:Add(PathJoin(self.path, "../../../."))
settings.cc.includes:Add(PathJoin(self.path, "../../../../."))
end