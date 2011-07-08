local path = _bam_path

Import(PathJoin(path, "../../build_framework.lua"))

---- initialize -----------------------
build_path = PathJoin(path, "build") .. "/"

local debug_conf 	= CreateDebugConf()
local profile_conf 	= CreateProfileConf()
local release_conf 	= CreateReleaseConf()

---- functions ------------------------
function Build(conf)
	BuildFramework(conf, {"base", "system", "math", "input", "graphics", "glfw", "glew"})

	srcfiles = Collect(PathJoin(path, "*.cpp"), PathJoin(path, "../doomview/tinyptc/*.c"), PathJoin(path, "../doomview/display.cpp"))
	objfiles = Compile(conf, srcfiles)
	exefile  = Link(conf, "quakeview", objfiles)

	PseudoTarget(conf.config_name, exefile)

	return exefile
end

---- build ----------------------------
Build(debug_conf)
Build(profile_conf)
DefaultTarget(Build(release_conf))
