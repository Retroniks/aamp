function Unit:Patch(settings)
	self:DefaultPatch(settings)

	settings.link.libs:Add("pthread")
	settings.link.libs:Add("m")

	if platform == "linux" then
		settings.link.libs:Add("atomic")
		--settings.link.libs:Add("dl")
	end

	settings.cc.includes:Add(PathJoin(self.path, "../../."))
	settings.cc.includes:Add(PathJoin(self.path, "../../../."))
end