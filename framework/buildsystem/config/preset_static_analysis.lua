ImportConfig("preset_common.lua")

-- -----------------------------------------------------------------
-- Function:	Config:Execute
-- Description: N/A
-- -----------------------------------------------------------------
function Config:Execute()
	if self.settings.compiler == "cl" or self.settings.compiler == "clang-cl" then
		self.settings.cc.flags:Add("/analyze")							-- Microsoft static analyzer
		self.settings.cc.flags:Add("/GL")								-- global optimizations
		self.settings.lib.flags:Add("/LTCG")							-- link-time code generation
		self.settings.link.flags:Add("/LTCG")							-- link-time code generation
	elseif self.settings.compiler == "clang" then
		self.settings.cc.flags:Add("--analyze")							-- Clang static analzyer
		self.settings.cc.flags:Add("-Wno-unused-command-line-argument") -- disable "argument unused during compilation: '-c'"
	elseif self.settings.compiler == "gcc" then
		self.settings.cc.flags:Add("-fanalyzer")						-- GCC static analzyer
		self.settings.cc.flags:Add("-fanalyzer-transitivity")			-- improve accuracy
	end
end