ImportConfig("preset_common.lua")
ImportConfig("preset_optimized.lua")

function Config:Execute()
	self.settings.cc.defines:Add("NDEBUG=1")

	if self.settings.compiler == "cl" then
		self.settings.cc.flags:Add("/GL")				-- global optimizations
		self.settings.lib.flags:Add("/LTCG")			-- link-time code generation
		self.settings.link.flags:Add("/LTCG")			-- link-time code generation
	elseif self.settings.compiler == "clang" then
		self.settings.cc.flags:Add("-flto")				-- link-time optimizations
		self.settings.link.flags:Add("-flto")			-- link-time optimizations
		self.settings.link.flags:Add("-s")				-- strip
	elseif self.settings.compiler == "gcc" then
		-- Link errors with LTO on FreeBSD 12.2 and GCC 10.2
--		self.settings.cc.flags:Add("-flto")				-- link-time optimizations
--		self.settings.link.flags:Add("-flto")			-- link-time optimizations
		self.settings.link.flags:Add("-s")				-- strip
	end
end