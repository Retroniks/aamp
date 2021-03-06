Unit:Using("../../input")

function Unit:IncludeInTarget(target)
	return target.name == "nix"
end

function Unit:Patch(settings)
	self:DefaultPatch(settings)

	settings.cc.defines:Add("F_WITH_INPUTDRV_NIXCONSOLE=1")
end