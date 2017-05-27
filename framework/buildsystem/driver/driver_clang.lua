function DriverClangMod_Link(label, output, inputs, settings)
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

function SetDriversClangMod(settings)
	SetDriversClang(settings)

	if settings.cc then
		local cc = os.getenv("CC")
		if cc ~= nil then
			print("buildsystem: CC=" .. cc)
			settings.cc.exe_c = cc
		else
			settings.cc.exe_c = "clang"
		end

		local cxx = os.getenv("CXX")
		if cxx ~= nil then
			print("buildsystem: CXX=" .. cxx)
			settings.cc.exe_cxx = cxx
		else
			settings.cc.exe_cxx = "clang++"
		end

		settings.cc.DriverCTest = DriverClang_CTest
	end

	if settings.link then
		settings.link.Driver = DriverClangMod_Link
	end

	rawset(settings, "compiler", "clang")
end
