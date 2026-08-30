Import("clangd.lua")

-- -----------------------------------------------------------------
-- Function:	GenerateZedSettings
-- Description: Writes settings.json
-- -----------------------------------------------------------------
local function GenerateZedSettings(zed_path)
	local file = TextWriter:Open(PathJoin(zed_path, "settings.json"))

	print("- writing file: " .. file.filename)

	file:Write(
[[{
	"file_scan_exclusions": [
		"**/.hg",
		"**/.hgsub*",
		"**/.bam",
		"**/.clangd",
		"**/.vscode",
		"**/.workspace"
	]
}]])

	file:Close()
end

-- -----------------------------------------------------------------
-- Function:	GenerateZedTasks
-- Description: Writes tasks.json
-- -----------------------------------------------------------------
local function GenerateZedTasks(root_path, zed_path, project)
	local file = TextWriter:Open(PathJoin(zed_path, "tasks.json"))
	local bam_pathname = PathUtil.GetBamExecutablePathName()
	local script_pathname = PathUtil.GetRelative(root_path, PathUtil.GetScriptPathnameAbsolute())
	local unit_name = PathFilename(project.target_unit.path)
	local enabled_options = BuildSystem:GetEnabledOptionsString()
	local working_directory = project.target_unit:GetWorkingDirectory()

	print("- writing file: " .. file.filename)

	file:SetSeparator(',')
	file:WriteBeginBlock('[')

	for _,cid in ipairs(BuildSystem.config_names) do
		local config = BuildSystem.configs[cid]
		for _,tid in ipairs(BuildSystem.target_names) do
			local target = BuildSystem.targets[tid]

			file:WriteBeginBlock('{')
			file:Write('"label": "%s|%s"', config.name, target.name)
			file:Write('"command": "%s"', bam_pathname)
			file:Write('"args": ["-r", "sc", "-s", "%s", "config=%s", "target=%s", "unit=%s", "option=%s"]', script_pathname, config.name, target.name, unit_name, enabled_options)
			file:Write('"cwd": "$ZED_WORKTREE_ROOT"')
			file:WriteEndBlock('}')
		end
	end

	file:WriteEndBlock(']')
	file:Close()
end

-- -----------------------------------------------------------------
-- Function:	GetZedWorktreePath
-- Description:	Convert a path to a Zed worktree-relative path
-- -----------------------------------------------------------------
local function GetZedWorktreePath(root_path, path)
	local relative_path = PathUtil.GetRelative(root_path, path)
	if relative_path == "" then
		return "$ZED_WORKTREE_ROOT"
	end

	return "$ZED_WORKTREE_ROOT/" .. relative_path
end

-- -----------------------------------------------------------------
-- Function:	GenerateZedDebug
-- Description: Writes debug.json
-- -----------------------------------------------------------------
local function GenerateZedDebug(root_path, zed_path, project)
	local file = TextWriter:Open(PathJoin(zed_path, "debug.json"))
	local working_directory = GetZedWorktreePath(root_path, project.target_unit:GetWorkingDirectory())

	print("- writing file: " .. file.filename)

	file:SetSeparator(',')
	file:WriteBeginBlock('[')

	local build_infos = BuildSystem:GatherBuildInfos()

	for _,cid in ipairs(BuildSystem.config_names) do
		local config = BuildSystem.configs[cid]
		for _,tid in ipairs(BuildSystem.target_names) do
			local target = BuildSystem.targets[tid]
			local build_info = build_infos[cid][tid]
			local executable_pathname = GetZedWorktreePath(root_path, PathJoin(root_path, build_info.executables[project.target_unit.path]))

			file:WriteBeginBlock('{')
			file:Write('"label": "%s|%s"', config.name, target.name)
			file:Write('"build": "%s|%s"', config.name, target.name)
			file:Write('"request": "launch"')
			file:Write('"adapter": "CodeLLDB"')
			file:Write('"program": "%s"', executable_pathname)
			file:Write('"cwd": "%s"', working_directory)
			file:WriteEndBlock('}')
		end
	end

	file:WriteEndBlock(']')
	file:Close()
end

-- -----------------------------------------------------------------
-- Function:	GenerateZedWorkspace
-- Description: N/A
-- -----------------------------------------------------------------
local function GenerateZedWorkspace(workspace_path)
	local root_path = PathUtil.GetScriptPath()--PathDir(workspace_path)
	local zed_path = PathJoin(root_path, ".zed")
	local target_project = BuildSystem:GetWorkspaceSingleProject()
	if not target_project then
		return
	end

	print("- target project: " .. target_project.name)

	-- Create .zed directory
	MakeDirectory(zed_path)

	-- Generate Zed configuration files
	GenerateZedSettings(zed_path)
	GenerateZedTasks(root_path, zed_path, target_project)
	GenerateZedDebug(root_path, zed_path, target_project)

	-- Generate clangd files
	GenerateClangdFiles(workspace_path)
end

BuildSystem:AddWorkspace("zed", "Zed", "Generate Zed workspace?", GenerateZedWorkspace)
