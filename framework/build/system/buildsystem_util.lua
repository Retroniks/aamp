SettingUtil = {}
SettingUtil.DisableWarnings = function(settings)
	if settings.compiler_family == "cl" then
		settings.cc.flags:Remove("/W1")
		settings.cc.flags:Remove("/W2")
		settings.cc.flags:Remove("/W3")
		settings.cc.flags:Add("/w")
	else
		settings.cc.flags:Add("-w")
	end
end