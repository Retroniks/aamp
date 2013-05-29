unit:Using("../base")

function Unit:Patch(settings)
	self:DefaultPatch(settings)

	settings.cc.defines:Add("MODULE_MOD=1")
	settings.cc.defines:Add("MODULE_MTM=1")
	settings.cc.defines:Add("MODULE_S3M=1")
	settings.cc.defines:Add("MODULE_XM=1")
end