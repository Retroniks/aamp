ImportConfig("preset_common.lua")

function Config.Execute()
	config.settings.cc.defines:Add("NDEBUG=1")
	config.settings.cc.defines:Add("F_ENABLE_ASSERT=1")

	if config.settings.compiler == "cl" then
		config.settings.cc.flags:Add("/MT")				-- runtime
		config.settings.cc.flags:Add("/O2")				-- maximize speed
		config.settings.cc.flags:Add("/GR-")			-- disable rtti
		config.settings.cc.flags:Add("/GS-")			-- disable security checks

		config.settings.link.flags:Add("/OPT:REF")		-- strip unreferenced
	else
		config.settings.cc.flags:Add("-O3")
		config.settings.cc.flags_cxx:Add("-fno-rtti")
	end
end