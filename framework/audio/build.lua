unit:Using("../base")

function Unit:Patch(settings)
	self:DefaultPatch(settings)

	settings.cc.defines:Add("MODULE_MOD")
	settings.cc.defines:Add("MODULE_MTM")
	settings.cc.defines:Add("MODULE_S3M")
	settings.cc.defines:Add("MODULE_XM")
end