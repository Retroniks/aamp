Unit:Using("../../sdk/glew")
Unit:Using("../../graphics")

function Unit:Patch(settings)
	self:DefaultPatch(settings)

	if family == "windows" then
		settings.link.libs:Add("opengl32")
	elseif family == "unix" then
		settings.link.libs:Add("X11")
		settings.link.libs:Add("GL")
	end
end