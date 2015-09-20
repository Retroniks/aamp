Import(PathJoin(_bam_path, "../../bam.lua")) -- abs path hack

BuildSettings()

local info = {
	bam = "../../../tools/bam",
	bam_args = "",
	build = true,
	script = "../bam.lua",
	exe_base = "../testbed",
	exe_args = ""
}

local projects = {}
table.insert(projects, GenerateVisualStudioProject("libframework", "../../../", {"*.h", "*.c", "*.cpp", "*.lua"}, info))

GenerateVisualStudioSolution("testbed", projects)
