Import("util/util.lua")
Import("util/path.lua")
Import("util/settings.lua")
Import("util/textwriter.lua")
Import("util/language_ext.lua")

Import("compiler/compiler_cl.lua")
Import("compiler/compiler_gcc.lua")
Import("compiler/compiler_clang.lua")

BuildSystem = {
	units = {},
	unit_stack = {},
	targets = {},
	configs = {},
	projects = {},
	workspaces = {},
	use_hash_intermediate_path = false
}

Import("unit.lua")
Import("config.lua")
Import("target.lua")

-- -----------------------------------------------------------------
-- Function:	MakeIntermediateOutput
-- Description: N/A
-- -----------------------------------------------------------------
local function MakeIntermediateOutput(path)
	if BuildSystem.use_hash_intermediate_path then
		-- No directories in output path
		return PathBase(PathFilename(path)) .. "_" .. PathHash(PathDir(path))
	else
		local any_removed

		-- Strip file extension
		path = PathBase(path)
		-- Strip module path prefix
		path, any_removed = path:strip_common_prefix(PathUtil.ModulePath())
		-- Strip root and parent directory prefixes
		path, any_removed = path:strip_common_prefix("/")
		repeat
			path, any_removed = path:strip_common_prefix("../")
		until not any_removed

		return path
	end
end

-- -----------------------------------------------------------------
-- Function:	IntermediateOutputObj
-- Description: N/A
-- -----------------------------------------------------------------
local function IntermediateOutputObj(settings, input)
	local outdir = PathJoin(config.outdir, "obj")
	return PathJoin(outdir, MakeIntermediateOutput(input))
end

-- -----------------------------------------------------------------
-- Function:	IntermediateOutputLib
-- Description: N/A
-- -----------------------------------------------------------------
local function IntermediateOutputLib(settings, input)
	local outdir = PathJoin(config.outdir, "lib")
	return PathJoin(outdir, MakeIntermediateOutput(input))
end

-- -----------------------------------------------------------------
-- Function:	IntermediateOutput
-- Description: N/A
-- -----------------------------------------------------------------
local function IntermediateOutput(settings, input)
	return PathJoin(config.outdir, PathBase(PathFilename(input)) .. settings.config_ext)
end

-- -----------------------------------------------------------------
-- Function:	AddUnit
-- Description: N/A
-- -----------------------------------------------------------------
function BuildSystem:AddUnit(path)
	local full_path = PathJoin(PathUtil.ModulePath(), path)
	local unit = NewUnit(full_path)

	Unit = unit
	table.insert(self.unit_stack, unit)
	Import(PathJoin(unit.path, "build.lua"))
	table.remove(self.unit_stack, #self.unit_stack)
	Unit = self.unit_stack[#self.unit_stack]

	self.units[full_path] = unit

	return unit
end

-- -----------------------------------------------------------------
-- Function:	AddProject
-- Description: Add project for workspace generation (e.g. Visual Studio)
-- Parameters:	name - Name of the project
--				source_path - Path to the source directory
--				user_filters - User file filters, e.g. { "*.cpp", "*.h" }
--				target_unit - Target unit to launch
--				default - If true this project will be the default if only one is supported (VSCode)
-- -----------------------------------------------------------------
function BuildSystem:AddProject(name, source_path, user_filters, target_unit, default)
	if target_unit ~= nil then
		target_unit:Init()
	end

	if default == true then
		assert(target_unit ~= nil, "Default project must have a target unit")
		assert(target_unit.executable, "Default project must be an executable")
		assert(self:GetDefaultProject() == nil, "Only one project can be the default")
	end

	local project = {
		name = name,
		source_path = PathJoin(PathUtil.ModulePath(), source_path),
		user_filters = user_filters,
		target_unit = target_unit,
		default = default
	}

	TableLock(project)

	table.insert(self.projects, project)
end

-- -----------------------------------------------------------------
-- Function:	AddWorkspace
-- Description: Add workspace implementation (e.g. Visual Studio)
-- Parameters:	name - Name of the workspace
--				prompt - Prompt to ask the user if they want to generate the workspace
--				generator - Function to generate the workspace
-- -----------------------------------------------------------------
function BuildSystem:AddWorkspace(short_name, long_name, prompt, Generator)
	local workspace = {
		long_name = long_name,
		prompt = prompt,
		Generator = Generator
	}

	TableLock(workspace)

	assert(self.workspaces[short_name] == nil, "Workspace '" .. short_name .. "' already exists")
	self.workspaces[short_name] = workspace
end

-- -----------------------------------------------------------------
-- Function:	BuildSystem:GetDefaultProject
-- Description: N/A
-- -----------------------------------------------------------------
function BuildSystem:GetDefaultProject()
	for _,p in ipairs(self.projects) do
		if p.default == true then
			return p
		end
	end

	return nil
end

-- -----------------------------------------------------------------
-- Function:	DeoptimizeUnit
-- Description: N/A
-- -----------------------------------------------------------------
function BuildSystem:DeoptimizeUnit(path, config)
	local full_path = PathJoin(PathUtil.ModulePath(), path)

	if self.units[full_path] ~= nil then
		self.units[full_path]:Deoptimize(config)
	else
		print("buildsystem: deoptimize: unit '" .. path .. "' does not exist")
	end
end

-- -----------------------------------------------------------------
-- Function:	BuildPatchList
-- Description: Builds a list of patch dependencies for a given unit
-- -----------------------------------------------------------------
function BuildSystem:BuildPatchList(unit, target)
	local list = {}
	local list_set = {}

	for _,inc in ipairs(unit.using_table) do
		local other_unit = self.units[inc]
		if other_unit:IncludeInTarget(target) then
			local dependency_list = BuildSystem:BuildPatchList(other_unit, target)
			table.insert(dependency_list, inc)
			for _,dep in ipairs(dependency_list) do
				if list_set[dep] == nil then
					list_set[dep] = true
					table.insert(list, dep)
				end
			end
		end
	end

	return list
end

-- -----------------------------------------------------------------
-- Function:	BuildUnits
-- Description: Builds all units in the build system
-- -----------------------------------------------------------------
function BuildSystem:BuildUnits()
	local verbose = GetScriptArgBool("build.verbose", false)

	local target_names = {}
	if ScriptArgs["target"] then
		local split_targets = string.split(ScriptArgs["target"], ",")
		for _,v in ipairs(split_targets) do
			if self.targets[v] == nil then
				print("buildsystem: target '" .. v .. "' does not exist")
				return
			end
			table.insert(target_names, v)
		end
	else
		for k,target in pairs(self.targets) do
			if target.default == true then
				table.insert(target_names, k)
				print("buildsystem: using default target '" .. k .. "'")
			end
		end
	end
	if #target_names == 0 then
		print("buildsystem: no targets provided. syntax: target=<name>[,<name2>,...]")
		return
	end

	local config_names = {}
	if ScriptArgs["config"] then
		local split_configs = string.split(ScriptArgs["config"], ",")
		for _,v in ipairs(split_configs) do
			if self.configs[v] == nil then
				print("buildsystem: config '" .. v .. "' does not exist")
				return
			end
			table.insert(config_names, v)
		end
	else
		print("buildsystem: no configs provided. syntax: config=<name>[,<name2>,...]")
		return
	end

	print("buildsystem: building " .. table.size(self.units) .. " units")

	local settings = NewSettings()
	settings.optimize = 0
	settings.debug = 0
	settings.cc.Output = IntermediateOutputObj
	settings.lib.Output = IntermediateOutputLib
	settings.link.Output = IntermediateOutput
	settings.dll.Output = IntermediateOutput

	for _,t in ipairs(target_names) do
		target = self.targets[t]
		target.settings = settings:Copy()
		target.settings.config_ext = ""

		for _,hook in ipairs(target.hooks) do
			hook:Execute()
		end

		for _,c in ipairs(config_names) do
			config = self.configs[c]
			config.outdir = ".bam/" .. config.name .. "/" .. target.name .. "/" .. target.settings.compiler
			config.settings = target.settings:Copy()
			config.settings.config_ext = ""

			for _,hook in ipairs(config.hooks) do
				hook:Execute()
			end

			for path,unit in pairs(self.units) do
				unit:Init()
			end

			for path,unit in pairs(self.units) do
				unit.settings = config.settings:Copy()
				unit.settings.config_ext = target.settings.config_ext .. config.settings.config_ext

				if unit:IncludeInTarget(target) then
					local patch_list = self:BuildPatchList(unit, target)

					if verbose then
						print("Unit " .. path)
						print("\tuses")
						for _,u in ipairs(unit.using_table) do
							print("\t\t" .. u)
						end
						print("\twill link")
						for _,u in ipairs(patch_list) do
							print("\t\t" .. u)
						end
						print(" ")
					end

					for _,inc in ripairs(patch_list) do
						local other_unit = self.units[inc]
						other_unit:Patch(unit.settings)
					end

					unit:Patch(unit.settings)
					unit:PatchLocal(unit.settings)
				end
			end

			for path,unit in pairs(self.units) do
				if unit:RequireBuild() and unit:IncludeInTarget(target) then
					unit:Build()
				end
			end
		end
	end
end

-- -----------------------------------------------------------------
-- Function:	GenerateBuildInfo
-- Description:	Generates build information for a specified target and configuration.
--				This function processes the build system's targets, configurations,
--				and units to collect and return all defines and include paths required
--				for the build process.
-- -----------------------------------------------------------------
function BuildSystem:GenerateBuildInfo(target_name, config_name)
	target = self.targets[target_name]
	config = self.configs[config_name]

	-- Silence prints
	local builtin_print = print
	print = function() end

	-- Execute targets
	target.settings = NewSettings()
	target.settings.config_ext = ""
	for _,hook in ipairs(target.hooks) do
		hook:Execute()
	end

	-- Execute configs
	config.outdir = ".bam/"
	config.settings = target.settings:Copy()
	config.settings.config_ext = ""
	for _,hook in ipairs(config.hooks) do
		hook:Execute()
	end

	-- Initialize units
	for path,unit in pairs(self.units) do
		unit:Init()
	end

	-- Patch units
	for path,unit in pairs(self.units) do
		unit.settings = config.settings:Copy()
		unit.settings.config_ext = target.settings.config_ext .. config.settings.config_ext

		if unit:IncludeInTarget(target) then
			local patch_list = self:BuildPatchList(unit, target)

			for _,inc in ripairs(patch_list) do
				local other_unit = self.units[inc]
				other_unit:Patch(unit.settings)
			end

			unit:Patch(unit.settings)
			unit:PatchLocal(unit.settings)
		end
	end

	-- Restore print
	print = builtin_print

	-- Collect all defines and include paths
	local defines = {}
	local include_paths = {}

	for path,unit in pairs(self.units) do
		for i,v in ipairs(unit.settings.cc.defines) do
			if not table.contains(defines, v) then
				table.insert(defines, v)
			end
		end
		for i,v in ipairs(unit.settings.cc.includes) do
			local include_path = PathJoin(PathUtil.CWD(), v)
			if not table.contains(include_paths, include_path) then
				table.insert(include_paths, include_path)
			end
		end
	end

	return defines, include_paths
end

-- -----------------------------------------------------------------
-- Function:	GenerateWorkspace
-- Description: Generates workspace files for supported IDEs (e.g. Visual Studio, Visual Studio Code).
-- -----------------------------------------------------------------
function BuildSystem:GenerateWorkspace()
	if #self.projects == 0 then
		print("buildsystem: no projects defined, no workspace generated")
		return
	end
	if not BuildSystem:GetDefaultProject() then
		print("buildsystem: no default project defined, no workspace generated")
		return
	end
	
	local workspace_path = PathUtil.WorkspacePath()
	MakeDirectory(workspace_path)

	print("buildsystem: generating workspace in '" .. workspace_path .. "':")

	local sorted_workspace_keys = {}
	for k,_ in pairs(self.workspaces) do
		table.insert(sorted_workspace_keys, k)
	end
	table.sort(sorted_workspace_keys)
	
	local arg = ScriptArgs["workspace.generate"]
	local print_help = arg == ""

	-- Generate
	if not print_help then
		local interactive_mode = arg == "interactive"

		if interactive_mode then
			-- Interactive mode
			for _,k in ipairs(sorted_workspace_keys) do
				local workspace = self.workspaces[k]
				if workspace.prompt and Ask("> " .. workspace.prompt) then
					workspace.Generator(workspace_path)
				end
			end
		else
			-- From command-line argument
			local workspace_keys = string.split(arg, ",")
			for _,k in ipairs(workspace_keys) do
				local workspace = self.workspaces[k]
				if workspace ~= nil then
					workspace.Generator(workspace_path)
				else
					print("  unknown workspace target '" .. k .. "'")
					print_help = true
					break
				end
			end
		end
	end

	-- Print help if anything went wrong
	if print_help then
		print("  supported workspace targets:")
		print("  - 'interactive' = Interactive mode")

		for _,k in ipairs(sorted_workspace_keys) do
			print("  - '" .. k .. "' = " .. self.workspaces[k].long_name)
		end
	end
end

-- -----------------------------------------------------------------
-- Function:	Run
-- Description: Main entry point for the build system
-- -----------------------------------------------------------------
function BuildSystem:Run()
	-- Import bam_local.lua if existing. This can be used to deoptimize units
	local local_script = PathJoin(PathUtil.ModulePath(), "bam_local.lua")
	if FileExists(local_script) then
		Import(local_script)
	end

	if ScriptArgs["workspace.generate"] ~= nil then
		self:GenerateWorkspace()
	else
		self:BuildUnits()
	end
end

-- Import workspace generators after buildsystem is defined
Import("ide/visual_studio.lua")
Import("ide/visual_studio_code.lua")