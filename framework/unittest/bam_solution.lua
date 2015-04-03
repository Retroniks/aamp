Import(PathJoin(_bam_path, "../bam.lua")) -- abs path hack

BuildSettingsOnly()

local info = {
	bam = "../../tools/bam",
	build = true,
	script = "../../bam.lua",
	exe_base = "unittest",
	exe_args = ""
}

local projects = {}
table.insert(projects, GenerateMSVCProject("libframework", "../../", {"*.h", "*.c", "*.cpp", "*.lua"}, info))

GenerateMSVCSolution("unittest", projects)
