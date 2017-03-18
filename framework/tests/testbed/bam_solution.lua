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
table.insert(projects, GenerateVisualStudioProject("libframework", "../../../", {}, info))

GenerateVisualStudioSolution("testbed", projects)
