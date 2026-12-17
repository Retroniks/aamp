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

-- -----------------------------------------------------------------
-- Function:	EnableExceptions
-- Description: N/A
-- -----------------------------------------------------------------
function SettingsUtil.EnableExceptions(settings)
	if settings.compiler == "cl" or settings.compiler == "clang-cl" then
		settings.cc.flags:Remove("/EHs-c-")
		settings.cc.flags:Add("/EHsc")
		settings.cc.defines:Remove("_HAS_EXCEPTIONS=0")
		settings.cc.defines:Add("_HAS_EXCEPTIONS=1")
	else
		settings.cc.flags_cxx:Remove("-fno-exceptions")
		settings.cc.flags_cxx:Add("-fexceptions")
	end
end

-- -----------------------------------------------------------------
-- Function:	EnableRtti
-- Description: N/A
-- -----------------------------------------------------------------
function SettingsUtil.EnableRtti(settings)
	if settings.compiler == "cl" or settings.compiler == "clang-cl" then
		settings.cc.defines:Remove("_HAS_STATIC_RTTI=0")
		settings.cc.flags:Remove("/GR-")
		settings.cc.flags:Add("/GR")
	else
		settings.cc.flags_cxx:Remove("-fno-rtti")
		settings.cc.flags_cxx:Add("-frtti")
	end
end
