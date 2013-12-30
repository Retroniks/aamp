Unit:Using("../../sdk/sdl2")

function Unit:Patch(settings)
	self:DefaultPatch(settings)

	if family == "windows" then
		settings.link.libs:Add("winmm")
		settings.link.libs:Add("shell32")
	end

	settings.cc.includes:Add(PathJoin(self.path, "../../."))
	settings.cc.includes:Add(PathJoin(self.path, "../../../."))

	-- Memory debug doesn't work with std::
	settings.cc.defines:Remove("F_ENABLE_MEMDEBUG=1")
end