ImportConfig("preset_common.lua")
ImportConfig("preset_debug_info.lua")

function Config:Execute()
	self.settings.config_ext = "_a"
	self.settings.cc.defines:Add("F_ANALYZE=1")

	if self.settings.compiler == "cl" then
		self.settings.cc.flags:Add("/MTd")			-- TODO: no runtime set by includes
		self.settings.cc.flags:Add("/Ox")
		self.settings.cc.flags:Add("/analyze")
		self.settings.cc.flags:Add("/fsanitize=address")

		self.settings.cc.flags:Add("/wd6255")			-- _alloca indicates failure by raising a stack overflow exception
	else
		self.settings.cc.flags:Add("-fno-omit-frame-pointer")
		self.settings.cc.flags:Add("-fsanitize=address")
		self.settings.link.flags:Add("-fsanitize=address")
	end
end