SettingsUtil = {}

-- -----------------------------------------------------------------
-- Function:	DisableWarnings
-- Description: N/A
-- -----------------------------------------------------------------
function SettingsUtil.DisableWarnings(settings)
	if settings.compiler == "cl" or settings.compiler == "clang-cl" then
		settings.cc.flags:Remove("/analyze")
		settings.cc.flags:Remove("/W4")
		settings.cc.flags:Add("/w")
	else
		settings.cc.flags:Add("-w")
		settings.cc.flags:Remove("-ansi")
	end
end

-- -----------------------------------------------------------------
-- Function:	Deoptimize
-- Description: N/A
-- -----------------------------------------------------------------
function SettingsUtil.Deoptimize(settings)
	if settings.compiler == "cl" or settings.compiler == "clang-cl" then
		settings.cc.flags:Remove("/O1")
		settings.cc.flags:Remove("/O2")
		settings.cc.flags:Remove("/Ox")
		settings.cc.flags:Add("/Od")
		settings.cc.flags:Add("/Z7")
	else
		settings.cc.flags:Remove("-O3")
		settings.cc.flags:Remove("-O2")
		settings.cc.flags:Remove("-O1")
		settings.cc.flags:Add("-g")
	end
end