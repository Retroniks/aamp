Unit:Using("../../input")

function Unit:IncludeInTarget(target)
	return target.name == "windows"
end

function Unit:Patch(settings)
	self:DefaultPatch(settings)

	settings.cc.defines:Add("F_WITH_INPUTDRV_WINCONSOLE=1")
end