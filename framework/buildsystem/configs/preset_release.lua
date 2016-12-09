ImportConfig("preset_common.lua")
ImportConfig("preset_optimized.lua")

function Config.Execute()
	config.settings.cc.defines:Add("F_RELEASE=1")

	if config.settings.compiler == "cl" then
		config.settings.cc.flags:Add("/GL")				-- global optimizations
		config.settings.lib.flags:Add("/LTCG")			-- link-time code generation
		config.settings.link.flags:Add("/LTCG")			-- link-time code generation
	end
end
