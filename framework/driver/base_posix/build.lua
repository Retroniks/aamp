function Unit:Patch(settings)
	self:DefaultPatch(settings)

	settings.link.libs:Add("atomic")
	settings.link.libs:Add("pthread")

	settings.cc.includes:Add(PathJoin(self.path, "../../."))
	settings.cc.includes:Add(PathJoin(self.path, "../../../."))
end