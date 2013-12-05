Unit:Using("../../sdk/glfw")

function Unit:Patch(settings)
	self:DefaultPatch(settings)

	settings.cc.includes:Add(PathJoin(self.path, "../../."))
	settings.cc.includes:Add(PathJoin(self.path, "../../../."))
end