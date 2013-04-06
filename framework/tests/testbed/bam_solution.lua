Import(PathJoin(_bam_path, "../../bam.lua")) -- abs path hack

BuildUnits()

local info = {
	bam = "bam",
	build = true,
	script = "../bam.lua",
	exe_base = "../testbed",
	exe_args = ""
}

local projects = {}
table.insert(projects, GenerateMSVCProject("libframework", "../../../", {"*.h", "*.c", "*.cpp", "*.lua"}, info))

GenerateMSVCSolution("testbed", projects)
