function Unit:Patch(settings)
	self:DefaultPatch(settings)

	if platform == "linux" then
		settings.link.libs:Add("atomic")
	end

	settings.link.libs:Add("pthread")

	settings.cc.includes:Add(PathJoin(self.path, "../../."))
	settings.cc.includes:Add(PathJoin(self.path, "../../../."))
end