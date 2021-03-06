ImportConfig("preset_common.lua")
ImportConfig("preset_optimized.lua")

function Config.Execute()
	config.settings.cc.defines:Add("F_RELEASE=1")

	if config.settings.compiler == "cl" then
		config.settings.cc.flags:Add("/GL")				-- global optimizations
		config.settings.lib.flags:Add("/LTCG")			-- link-time code generation
		config.settings.link.flags:Add("/LTCG")			-- link-time code generation
	elseif config.settings.compiler == "clang" then
		config.settings.cc.flags:Add("-flto")			-- link-time optimizations
		config.settings.link.flags:Add("-flto")			-- link-time optimizations
		config.settings.link.flags:Add("-s")			-- strip
	elseif config.settings.compiler == "gcc" then
		-- Link errors with LTO on FreeBSD 12.2 and GCC 10.2
--		config.settings.cc.flags:Add("-flto")			-- link-time optimizations
--		config.settings.link.flags:Add("-flto")			-- link-time optimizations
		config.settings.link.flags:Add("-s")			-- strip
	end
end