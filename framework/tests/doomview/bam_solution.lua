Import(PathJoin(PathDir(ModuleFilename()), "../../bam.lua"))

AddUnit(".")

local info = {
	bam = "../../../tools/bam",
	bam_args = "",
	build = true,
	script = "../bam.lua",
	exe_base = "../doomview",
	exe_args = ""
}

local projects = {}
table.insert(projects, GenerateVisualStudioProject("libframework", "../../../", {}, info))

GenerateVisualStudioSolution("doomview", projects)
