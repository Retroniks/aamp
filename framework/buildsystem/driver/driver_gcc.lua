
function DriverGCCMod_Link(label, output, inputs, settings)
	local e = settings.link.exe .. " -o " .. output
	local e = e .. " " .. settings.link.inputflags .. " " .. TableToString(inputs, '', ' ') 
	local e = e .. "-Wl,--start-group ".. TableToString(settings.link.extrafiles, '', ' ') .. " -Wl,--end-group "
	local e = e .. TableToString(settings.link.libpath, '-L', ' ')
	local e = e .. "-Wl,--start-group ".. TableToString(settings.link.libs, '-l', ' ') .. " -Wl,--end-group "
	local e = e .. TableToString(settings.link.frameworkpath, '-F', ' ')
	local e = e .. TableToString(settings.link.frameworks, '-framework ', ' ')
	local e = e .. settings.link.flags:ToString()
	AddJob(output, label, e)
end

function SetDriversGCCMod(settings)
	SetDriversGCC(settings)

	if settings.link then
		settings.link.Driver = DriverGCCMod_Link
	end

	rawset(settings, "compiler", "gcc")
end