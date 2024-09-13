Import("framework/bam.lua")

--AddUnit("source/code/cli")
AddUnit("source/code/gui")

local info_cli = {
	bam = "framework/tools/bam",
	bam_args = "",
	build = false,
	script = "bam.lua",
	exe_base = "aamp_cli",
	exe_args = "",
	workingdirectory = "source"
}

local info_gui = {
	bam = "framework/tools/bam",
	bam_args = "",
	build = true,
	script = "bam.lua",
	exe_base = "aamp",
	exe_args = "",
	workingdirectory = "source"
}

local projects = {}
--table.insert(projects, GenerateVisualStudioProject("aamp_cli", "source/code", {}, info_cli))
table.insert(projects, GenerateVisualStudioProject("aamp", "source/code", {}, info_gui))
table.insert(projects, GenerateVisualStudioProject("framework", "framework", {}, info_gui))

GenerateVisualStudioSolution("aamp", projects)