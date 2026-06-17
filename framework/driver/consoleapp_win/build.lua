Unit:Using("../../consoleapp")
Unit:Using("../../input")

function Unit:IncludeInTarget(target)
	return string.sub(target.name, 1, 3) == "win"
end

function Unit:Patch(settings, target, config)
	self:DefaultPatch(settings, target, config)

	settings.cc.defines:Add("F_WITH_INPUTDRV_WINCONSOLE=1")

	if settings.compiler == "cl" or settings.compiler == "clang-cl" then
		settings.link.flags:Add("/subsystem:console")
	end
end
