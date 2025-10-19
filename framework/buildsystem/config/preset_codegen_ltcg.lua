ImportConfig("preset_common.lua")

-- -----------------------------------------------------------------
-- Function:	Config:Execute
-- Description: N/A
-- -----------------------------------------------------------------
function Config:Execute()
	if self.settings.compiler == "cl" then
		self.settings.cc.flags:Add("/GL")								-- global optimizations
		self.settings.lib.flags:Add("/LTCG")							-- link-time code generation
		self.settings.link.flags:Add("/LTCG")							-- link-time code generation
	elseif self.settings.compiler == "clang-cl" then
		self.settings.cc.flags:Add("-flto=full")						-- link-time optimizations
		self.settings.lib.flags:Add("/LTCG")							-- link-time code generation
		self.settings.link.flags:Add("/LTCG")							-- link-time code generation
	elseif self.settings.compiler == "clang" then
		self.settings.cc.flags:Add("-flto=full")						-- link-time optimizations
	elseif self.settings.compiler == "gcc" then
		self.settings.cc.flags:Add("-flto=auto")						-- link-time optimizations (auto = number of threads)
	end
end