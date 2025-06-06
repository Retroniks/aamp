Unit:Using("../../app")
Unit:Using("../../input")

function Unit:IncludeInTarget(target)
	return target.name == "nix"
end

function Unit:Patch(settings, target, config)
	self:DefaultPatch(settings, target, config)

	settings.cc.defines:Add("F_WITH_INPUTDRV_POSIX=1")
end