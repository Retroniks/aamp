ImportConfig("preset_release.lua")

function Config.Execute()
	config.settings.cc.defines:Add("F_RELEASE=1")
end