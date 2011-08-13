local path = Path(PathDir(ModuleFilename())) .. "/"

---- helper funcions -------------------
local function CreateSubproject(src, defines, libs, batchable)
	return { src, defines, libs, batchable }
end

local function glfw_platform()
	if family == "windows" then
		return "win32"
	else
		return "x11"
	end
end

local function opengl_libs()
	if family == "windows" then
		return {"opengl32"}
	else
		return {"GL"}
	end
end

local function portaudio_libs()
	if platform == "linux" then
		return {"asound"}
	else
		return { }
	end
end

---- initialize -----------------------
files_per_batch			= 0
batch_exception			= "agent_win.cpp system_win.cpp terminalutil_win.cpp vsscanf.cpp dpp_mesh.cpp"
build_path				= ""

local libpaths			= { _bam_path .. "." }
local includepaths 		= {	path .. "..",
							path .. ".",
							path .. "sdk/glfw/lib",
							path .. "sdk/glfw/lib/" .. glfw_platform(),
							path .. "sdk/portaudio",
							path .. "sdk/portaudio/common",
							path .. "sdk/portaudio/os/unix" }

local subprojects = {}
subprojects["base"				] = CreateSubproject( CollectRecursive(path .. "base/*.cpp", path .. "sdk/tlsf/*.c"), {}, {}, true )
subprojects["system"			] = CreateSubproject( CollectRecursive(path .. "system/*.cpp"), {}, {}, true )
subprojects["math"				] = CreateSubproject( CollectRecursive(path .. "math/*.cpp"), {}, {}, true )
subprojects["input"				] = CreateSubproject( CollectRecursive(path .. "input/*.cpp"), {}, {}, true )
subprojects["net"				] = CreateSubproject( CollectRecursive(path .. "net/*.cpp"), {}, {}, true )
subprojects["audio"				] = CreateSubproject( CollectRecursive(path .. "audio/*.cpp"), {"MODULE_MOD", "MODULE_MTM", "MODULE_S3M", "MODULE_XM"}, {}, true )
subprojects["drv_net"			] = CreateSubproject( CollectRecursive(path .. "drv/net_posix/*.cpp"), {}, {}, false )
subprojects["drv_opengl"		] = CreateSubproject( CollectRecursive(path .. "drv/render_opengl/*.cpp"), {}, {}, true )
subprojects["drv_nullrender"	] = CreateSubproject( CollectRecursive(path .. "drv/render_null/*.cpp"), {}, {}, true )
subprojects["drv_portaudio"		] = CreateSubproject( CollectRecursive(path .. "drv/audio_portaudio/*.cpp"), {"AUDIO_USE_PORTAUDIO"}, {}, true )
subprojects["gui"				] = CreateSubproject( CollectRecursive(path .. "gui/*.cpp"), {}, {}, true )
subprojects["graphics"			] = CreateSubproject( CollectRecursive(path .. "render/*.cpp"), {}, {}, true )
subprojects["terminal"			] = CreateSubproject( CollectRecursive(path .. "terminal/*.cpp"), {}, {}, true )
subprojects["concurrent"		] = CreateSubproject( CollectRecursive(path .. "concurrent/*.cpp"), {}, {}, true )
subprojects["zlib"				] = CreateSubproject( Collect(path .. "sdk/zlib/*.c"), {}, {}, false )
subprojects["glew"				] = CreateSubproject( Collect(path .. "sdk/glew/*.c"), {}, {}, false )
subprojects["glfw"				] = CreateSubproject( Collect(path .. "sdk/glfw/*.c"), {"GLFW_NO_GLU"},  opengl_libs(), false )
subprojects["portaudio"			] = CreateSubproject( Collect(path .. "sdk/portaudio/*.c"), {}, portaudio_libs(), false )
subprojects["resampler"			] = CreateSubproject( Collect(path .. "sdk/resampler/*.cpp"), {}, {}, true )

---- global functions -----------------
function Batch(input, batch_filename)
	if files_per_batch <= 1 then
		return input
	end

	local batch_index = 0
	local batch_files = NewTable()

	while #input > 0 do
		local batch = ""
		local old_batch = ""
		local files_in_batch = 0
		local batch_file

		-- No internet connection, so whats a better way of doing this?
		if batch_index < 10 then
			batch_file = build_path .. batch_filename .. "0" .. batch_index .. ".cpp"
		else
			batch_file = build_path .. batch_filename .. batch_index .. ".cpp"
		end

		while files_in_batch < files_per_batch and #input > 0 do
			if string.find(batch_exception, PathFilename(input[1])) == nil then
				batch = batch .. "#include <" .. input[1] .. ">\n"
				files_in_batch = files_in_batch + 1
			else
				table.insert(batch_files, input[1])
			end
			table.remove(input, 1)
		end

		local file = io.open(batch_file, "r")
		if file then
			file:close()
			for line in io.lines(batch_file) do
				old_batch = old_batch .. line .. "\n"
			end
		end	

		if batch ~= old_batch then
			local file = io.open(batch_file, "w")
			file:write(batch)
			file:close()
		end
		
		batch_index = batch_index + 1
		table.insert(batch_files, batch_file)
	end

	return batch_files
end

function BuildFramework(conf, projects)
	local source = NewTable()
	local batch_source = NewTable()

	for i,v in ipairs(projects) do
		local subproj = subprojects[v]

		if subproj[4] then
			for i,v in ipairs(subproj[1]) do
				table.insert(batch_source, v)
			end
		else
			source:Merge(subproj[1])
		end

		conf.cc.defines:Merge(subproj[2])
		conf.link.libs:Merge(subproj[3])
	end

	source:Merge( Batch(batch_source, "framework") )

	-- add include paths
	for i,v in ipairs(includepaths) do
		conf.cc.includes:Add(v)
	end

	-- add lib paths
	for i,v in ipairs(libpaths) do
		conf.link.libpath:Add(v)
	end

	local objfiles = Compile(conf, source)
	local libfile  = StaticLibrary(conf, "libframework", objfiles)

	conf.link.extrafiles:Add(libfile)
end

function CreateBasicConf()
	local conf = NewSettings()

	-- defines
	if arch == "ppc" then
		conf.cc.defines:Add("F_CPU_PPC")
		conf.cc.defines:Add("F_CPU_ENDIAN_BIG")
	else
		conf.cc.defines:Add("F_CPU_X86")
		conf.cc.defines:Add("F_CPU_ENDIAN_LITTLE")
	end

	if family == "windows" then
		conf.cc.defines:Add("F_COMPILER_CL")
	else
		conf.cc.defines:Add("F_COMPILER_GCC")
	end

	if family == "windows" then
		conf.cc.defines:Add("F_PLATFORM_WINDOWS")
	elseif platform == "linux" then
		conf.cc.defines:Add("F_PLATFORM_LINUX")
	elseif platform == "macosx" then
		conf.cc.defines:Add("F_PLATFORM_OSX")
	end

	if family == "unix" then
		conf.cc.flags:Add("-Wstrict-aliasing -g")
	end

	if family == "windows" then
		conf.cc.flags:Add("/Oi")			-- enable intrinsic
		conf.cc.flags:Add("/W3")			-- set warning level
		conf.cc.flags:Add("/GF")			-- enable string pooling
		conf.cc.flags:Add("/GA")			-- optimize for windows
		conf.cc.flags:Add("/GR-")			-- disable rtti
		conf.cc.flags:Add("/EHs-c-")		-- disable exceptions
		conf.cc.flags:Add("/fp:fast")		-- fast floating point
		conf.cc.flags:Add("/arch:SSE2")		-- SSE required for fast int-float conversions
		conf.lib.flags:Add("/ignore:4221")	-- disable 'no public symbols found'
		conf.link.flags:Add("/ignore:4221")	-- disable 'no public symbols found'
		conf.link.libs:Add("ole32")
		conf.link.libs:Add("gdi32")
		conf.link.libs:Add("user32")
	end

	return conf
end

function CreateDebugConf()
	local conf = CreateBasicConf()
	conf.config_name = "debug"
	conf.config_ext = "_d"
	conf.debug = 1
	conf.optimize = 0
	conf.cc.defines:Add("F_CONF_DEBUG")
	conf.cc.defines:Add("F_ENABLE_ASSERT")
--	conf.cc.defines:Add("F_ENABLE_PROFILER")
--	conf.cc.defines:Add("F_ENABLE_MEMDEBUG")

	if family == "windows" then
		conf.cc.flags:Add("/RTC1")			-- enable run-time checks
	end

	return conf
end

function CreateProfileConf()
	local conf = CreateBasicConf()
	conf.config_name = "profile"
	conf.config_ext = "_p"
	conf.debug = 0
	conf.optimize = 1
	conf.cc.defines:Add("F_CONF_PROFILE")
--	conf.cc.defines:Add("F_ENABLE_ASSERT")
--	conf.cc.defines:Add("F_ENABLE_PROFILER")
--	conf.cc.defines:Add("F_ENABLE_MEMDEBUG")

	if family == "windows" then
		conf.cc.flags:Add("/Z7")			-- enable debug info
		conf.cc.flags:Add("/Ot")			-- favor code speed
		conf.cc.flags:Add("/GS-")			-- disable security checks
		conf.cc.flags:Add("/GL")			-- global optimizations
		conf.lib.flags:Add("/LTCG")
		conf.link.flags:Add("/LTCG")
		conf.link.flags:Add("/DEBUG")
	end

	return conf
end

function CreateReleaseConf()
	local conf = CreateBasicConf()
	conf.config_name = "release"
	conf.config_ext = ""
	conf.debug = 0
	conf.optimize = 1
	conf.cc.defines:Add("F_CONF_RELEASE")

	if family == "windows" then
		conf.cc.flags:Add("/Ot")			-- favor code speed
		conf.cc.flags:Add("/GS-")			-- disable security checks
		conf.cc.flags:Add("/GL")			-- global optimizations
		conf.lib.flags:Add("/LTCG")
		conf.link.flags:Add("/LTCG")
	end

	return conf
end
