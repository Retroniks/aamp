ImportConfig("preset_common.lua")
ImportConfig("preset_debug_info.lua")

function Config:Execute()
	if self.settings.compiler == "cl" then
		self.settings.cc.flags:Add("/MTd")				-- debug runtime
		self.settings.cc.flags:Add("/Od")				-- disable optimizations
		self.settings.cc.flags:Add("/RTC1")				-- enable run-time checks
	end
end
