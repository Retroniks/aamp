Unit:Using("../../sdk/glfw")

function Unit:PatchHeaders(settings)
	self:DefaultPatchHeaders(settings)

	settings.cc.includes:Add(PathJoin(self.path, "../../."))
	settings.cc.includes:Add(PathJoin(self.path, "../../../."))
end