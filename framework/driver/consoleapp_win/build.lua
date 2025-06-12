Unit:Using("../../app")
Unit:Using("../../input")

function Unit:IncludeInTarget(target)
	return target.name == "win"
end

function Unit:Patch(settings, target, config)
	self:DefaultPatch(settings, target, config)

	settings.cc.defines:Add("F_WITH_INPUTDRV_WINCONSOLE=1")

	if settings.compiler == "cl" then
		settings.link.flags:Add("/subsystem:console")
	end
end