function Unit:Patch(settings, target, config)
	self:DefaultPatch(settings, target, config)

	settings.link.libs:Add("pthread")
	settings.link.libs:Add("m")

	if platform == "linux" then
		settings.link.libs:Add("atomic")
		--settings.link.libs:Add("dl")
	elseif platform == "freebsd" then
		settings.link.libs:Add("execinfo")
		settings.link.libs:Add("util")
	end

	settings.cc.includes:Add(PathJoin(self.path, "../../."))
	settings.cc.includes:Add(PathJoin(self.path, "../../../."))
settings.cc.includes:Add(PathJoin(self.path, "../../../../."))
end
