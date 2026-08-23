-- -----------------------------------------------------------------
-- Function:	CustomDriverGCC_Link
-- Description: N/A
-- -----------------------------------------------------------------
local function CustomDriverGCC_Link(label, output, inputs, settings)
	local e = settings.link.exe .. " -o " .. output
	local e = e .. " " .. settings.link.inputflags
	local e = e .. " -Wl,--start-group "
	local e = e .. " " .. TableToString(inputs, '', ' ')
	local e = e .. TableToString(settings.link.extrafiles, '', ' ')
	local e = e .. " -Wl,--end-group "
	local e = e .. TableToString(settings.link.libpath, '-L', ' ')
	local e = e .. TableToString(settings.link.libs, '-l', ' ')
	local e = e .. TableToString(settings.link.frameworkpath, '-F', ' ')
	local e = e .. TableToString(settings.link.frameworks, '-framework ', ' ')
	local e = e .. settings.link.flags:ToString()
	local e = e .. settings.cc.flags:ToString() -- jmb: Compiler and linker flags should match when using LTO
	AddJob(output, label, e)
end

-- -----------------------------------------------------------------
-- Function:	SetCompilerGCC
-- Description: N/A
-- -----------------------------------------------------------------
function SetCompilerGCC(settings)
	SetDriversGCC(settings)
	settings.link.Driver = CustomDriverGCC_Link
	settings.cc.defines:Add("F_COMPILER_GCC=1")
	settings.compiler = "gcc"
end
