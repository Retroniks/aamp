Unit:Using("../../consoleapp")
Unit:Using("../../input")

function Unit:IncludeInTarget(target)
	return string.sub(target.name, 1, 3) == "nix"
end

function Unit:Patch(settings, target, config)
	self:DefaultPatch(settings, target, config)

	settings.cc.defines:Add("F_WITH_INPUTDRV_POSIX=1")
end
