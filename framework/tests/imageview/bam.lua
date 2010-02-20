local path = _bam_path .. "/"

Import(Path(path .. "../../build_framework.lua"))

---- initialize -----------------------
build_path = path .. "build/"

local debug_conf 	= CreateDebugConf()
local release_conf 	= CreateReleaseConf()

---- functions ------------------------
function Build(conf)
	BuildFramework(conf, {"base", "math", "input", "graphics", "glfw", "glew"})
	
	conf.link.flags:Add("/subsystem:windows")

	srcfiles = Collect(path .. "*.cpp")
	objfiles = Compile(conf, srcfiles)
	exefile  = Link(conf, "imageview", objfiles)

	PseudoTarget(conf.config_name, exefile)

	return exefile
end

---- build ----------------------------
Build(debug_conf)
DefaultTarget(Build(release_conf))
