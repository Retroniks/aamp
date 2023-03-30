ImportConfig("preset_debug.lua")

function Config.Execute()
	config.settings.config_ext = "_d"
	config.settings.cc.defines:Add("DEBUG=1")
	config.settings.cc.defines:Add("_DEBUG=1")
	config.settings.cc.defines:Add("F_DEBUG=1")
	config.settings.cc.defines:Add("F_NATIVE_RTTI=1")
	config.settings.cc.defines:Add("F_ENABLE_ASSERT=1")

	if config.settings.compiler == "cl" then
		config.settings.cc.defines:Add("F_ENABLE_MEMDEBUG=1")
	end
end