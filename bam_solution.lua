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
	working_dir = "source/data/"
}

local info_gui = {
	bam = "framework/tools/bam",
	bam_args = "",
	build = true,
	script = "bam.lua",
	exe_base = "aamp",
	exe_args = "",
	working_dir = "source/data/"
}

if family == "windows" then
	local projects = {}
	table.insert(projects, GenerateVisualStudioProject("aamp_cli", "source/code", {}, info_cli))
	table.insert(projects, GenerateVisualStudioProject("aamp", "source/code", {}, info_gui))
	table.insert(projects, GenerateVisualStudioProject("framework", "framework", {}, nil))

	GenerateVisualStudioSolution("aamp", projects)
else
	GenerateVisualStudioCodeFiles("aamp", info_gui)
end