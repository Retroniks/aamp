Unit:Using("../../base")

function Unit:Patch(settings, target, config)
	self:DefaultPatch(settings, target, config)

	settings.cc.defines:Add("F_WITH_NETDRV_POSIX=1")
end