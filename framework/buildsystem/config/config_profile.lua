ImportConfig("preset_release.lua")
ImportConfig("preset_debug_info.lua")

function Config:Execute()
	self.settings.config_ext = "_p"
	self.settings.cc.defines:Add("F_PROFILE=1")

	if self.settings.compiler == "cl" then
		self.settings.link.flags:Add("/PROFILE")
	end
end