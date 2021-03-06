Unit:Using("../../base")

function Unit:Patch(settings)
	self:DefaultPatch(settings)

	settings.cc.defines:Add("F_WITH_NETDRV_POSIX=1")
end