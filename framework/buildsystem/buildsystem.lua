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
local function IntermediateOutputObj(target, config)
	return function(settings, input)
		return PathJoin(PathJoin(config.output_directory, "obj"), MakeIntermediateOutput(input))
	end
end

-- -----------------------------------------------------------------
-- Function:	IntermediateOutputLib
-- Description: N/A
-- -----------------------------------------------------------------
local function IntermediateOutputLib(target, config)
	return function(settings, input)
		return PathJoin(PathJoin(config.output_directory, "lib"), MakeIntermediateOutput(input))
	end
end

-- -----------------------------------------------------------------
-- Function:	IntermediateOutput
-- Description: N/A
-- -----------------------------------------------------------------
local function IntermediateOutput(target, config)
	return function(settings, input)
		return PathJoin(config.output_directory, PathBase(PathFilename(input)) .. settings.config_ext)
	end
end

-- -----------------------------------------------------------------
-- Function:	AddUnit
-- Description: N/A
-- -----------------------------------------------------------------
function BuildSystem:AddUnit(path, automatic)
	local full_path = PathJoin(PathUtil.ModulePath(), path)
	local unit = NewUnit(full_path, automatic)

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
-- Function:	BuildDependencyList
-- Description: Builds a list of dependencies for a given unit
-- -----------------------------------------------------------------
function BuildSystem:BuildDependencyList(unit, target)
	local list = {}
	local list_set = {}

	for _,dep_path in ipairs(unit.dependencies) do
		local dep_unit = self.units[dep_path]
		if dep_unit:IncludeInTarget(target) then
			local subdep_list = BuildSystem:BuildDependencyList(dep_unit, target)
			table.insert(subdep_list, dep_path)
			for _,subdep_path in ipairs(subdep_list) do
				if list_set[subdep_path] == nil then
					list_set[subdep_path] = true
					table.insert(list, subdep_path)
				end
			end
		end
	end

	return list
end

-- -----------------------------------------------------------------
-- Function:	GetConfigsToBuild
-- Description: N/A
-- -----------------------------------------------------------------
local function GetConfigsToBuild(configs)
	local configs_to_build = {}

	if ScriptArgs["config"] then
		local split_configs = string.split(ScriptArgs["config"], ",")
		for _,v in ipairs(split_configs) do
			if configs[v] == nil then
				print("buildsystem: config '" .. v .. "' does not exist")
				return {}
			end
			table.insert(configs_to_build, v)
		end
	end

	return configs_to_build
end

-- -----------------------------------------------------------------
-- Function:	GetTargetsToBuild
-- Description: N/A
-- -----------------------------------------------------------------
local function GetTargetsToBuild(targets)
	local targets_to_build = {}

	if ScriptArgs["target"] then
		local split_targets = string.split(ScriptArgs["target"], ",")
		for _,v in ipairs(split_targets) do
			if targets[v] == nil then
				print("buildsystem: target '" .. v .. "' does not exist")
				return {}
			end
			table.insert(targets_to_build, v)
		end
	else
		for k,target in pairs(targets) do
			if target.default == true then
				table.insert(targets_to_build, k)
				print("buildsystem: using default target '" .. k .. "'")
			end
		end
	end

	return targets_to_build
end

-- -----------------------------------------------------------------
-- Function:	GetLeafUnits
-- Description: N/A
-- -----------------------------------------------------------------
local function GetLeafUnits(units)
	local leaf_units = {}
	for path,unit in pairs(units) do
		if unit.automatic == false then
			table.insert(leaf_units, path)
		end
	end
	return leaf_units
end

-- -----------------------------------------------------------------
-- Function:	GetUnitsToBuild
-- Description: N/A
-- -----------------------------------------------------------------
local function GetUnitsToBuild(units)
	local function FindMatchingLeafUnit(str, leaf_units)
		for _,path in ipairs(leaf_units) do
			if str == path or str == PathFilename(path) then
				return path
			end
		end
		return nil
	end

	local leaf_units = GetLeafUnits(units)
	local leaf_units_to_build = {}

	if ScriptArgs["unit"] then
		local split_units = string.split(ScriptArgs["unit"], ",")
		for _,unit_str in ipairs(split_units) do
			local unit_path = FindMatchingLeafUnit(unit_str, leaf_units)
			if unit_path ~= nil then
				table.insert(leaf_units_to_build, unit_path)
			else
				print("buildsystem: no unit name or path matching '" .. unit_str .. "' found")
				return {}
			end
		end
	else
		for _,path in ipairs(leaf_units) do
			table.insert(leaf_units_to_build, path)
		end
	end

	table.sort(leaf_units_to_build, function(a, b)
		return a < b
	end)

	return leaf_units_to_build
end

-- -----------------------------------------------------------------
-- Function:	BuildUnits
-- Description: Builds all units in the build system
-- -----------------------------------------------------------------
function BuildSystem:BuildUnits()
	local configs_to_build = GetConfigsToBuild(self.configs)
	if #configs_to_build == 0 then
		print("buildsystem: available configs are '" .. table.concat(table.keys(self.configs), ", ") .. "'")
		print("buildsystem: syntax: config=<name>[,<name2>,...]")
		return
	end

	local targets_to_build = GetTargetsToBuild(self.targets)
	if #targets_to_build == 0 then
		print("buildsystem: available targets are '" .. table.concat(table.keys(self.targets), ", ") .. "'")
		print("buildsystem: syntax: target=<name>[,<name2>,...] (or omit for default target)")
		return
	end

	local leaf_units_to_build = GetUnitsToBuild(self.units)
	if #leaf_units_to_build == 0 then
		print("buildsystem: available units are '" .. table.concat(GetLeafUnits(self.units), ", ") .. "'")
		print("buildsystem: syntax: unit=<name>[,<name2>,...] (or omit to for all leaf units)")
		return
	end

	-- Build targets
	for _,t in ipairs(targets_to_build) do
		-- Setup target
		local target = self.targets[t]
		target.settings = NewSettings()
		target.settings.config_ext = ""
		target.settings.optimize = 0 -- Not used but set internally by bam, so clear it
		target.settings.debug = 0 -- Not used but set internally by bam, so clear it
	
		for _,hook in ipairs(target.hooks) do
			hook.Execute(target)
		end

		-- Gather all units to build from leaf units
		local units_to_build = {}
		local build_info_str = "buildsystem: building units '"
		for i,path in ipairs(leaf_units_to_build) do
			units_to_build[path] = self.units[path]
			local dep_list = self:BuildDependencyList(self.units[path], target)
			for _,dep_path in ipairs(dep_list) do
				units_to_build[dep_path] = self.units[dep_path]
			end

			build_info_str = build_info_str .. PathFilename(path)
			if i < #leaf_units_to_build then
				build_info_str = build_info_str .. ", "
			end
		end

		-- Print build information
		build_info_str = build_info_str .. "' and " .. table.size(units_to_build) - #leaf_units_to_build .. " deps"
		build_info_str = build_info_str .. " for target='" .. target.name .. "', config='" .. table.concat(configs_to_build, ", ") .. "'"
		print(build_info_str)

		-- Initialize units
		for path,unit in pairs(units_to_build) do
			unit:Init()
		end

		-- Build configs
		for _,c in ipairs(configs_to_build) do
			-- Setup config
			local config = self.configs[c]
			config.output_directory = ".bam/" .. config.name .. "/" .. target.name
			config.settings = target.settings:Copy()
			config.settings.config_ext = ""

			for _,hook in ipairs(config.hooks) do
				hook.Execute(config)
			end

			-- Patch and build units
			for path,unit in pairs(units_to_build) do
				if unit:IncludeInTarget(target) and unit:IncludeInConfig(config) then
					local settings = config.settings:Copy()
					settings.cc.Output = IntermediateOutputObj(target, config)
					settings.lib.Output = IntermediateOutputLib(target, config)
					settings.link.Output = IntermediateOutput(target, config)
					settings.dll.Output = IntermediateOutput(target, config)
					settings.config_ext = target.settings.config_ext .. config.settings.config_ext

					local dep_list = self:BuildDependencyList(unit, target)
					for _,dep_path in ripairs(dep_list) do
						local dep_unit = self.units[dep_path]
						dep_unit:Patch(settings, target, config)
					end

					unit:Patch(settings, target, config)
					unit:PatchLocal(settings, target, config)
					unit:Build(settings)
				end
			end
		end
	end
end

-- -----------------------------------------------------------------
-- Function:	GatherBuildInfo
-- Description:	Gathers build information for a specified target and config
-- -----------------------------------------------------------------
function BuildSystem:GatherBuildInfo(target, config)
	-- Collect all defines and include paths
	local build_info ={
		defines = {},
		include_paths = {}
	}

	-- Silence prints
	local builtin_print = print
	print = function() end

	-- Setup target
	target.settings = NewSettings()
	target.settings.config_ext = ""
	target.settings.optimize = 0 -- Not used but set internally by bam, so clear it
	target.settings.debug = 0 -- Not used but set internally by bam, so clear it

	for _,hook in ipairs(target.hooks) do
		hook.Execute(target)
	end

	-- Setup config
	config.settings = target.settings:Copy()
	config.settings.config_ext = ""

	for _,hook in ipairs(config.hooks) do
		hook.Execute(config)
	end

	-- Initialize units
	for path,unit in pairs(self.units) do
		unit:Init()
	end

	-- Patch units
	for path,unit in pairs(self.units) do
		if unit:IncludeInTarget(target) and unit:IncludeInConfig(config) then
			local settings = config.settings:Copy()
			settings.config_ext = target.settings.config_ext .. config.settings.config_ext

			local dep_list = self:BuildDependencyList(unit, target)
			for _,dep_path in ripairs(dep_list) do
				local dep_unit = self.units[dep_path]
				dep_unit:Patch(settings, target, config)
			end

			unit:Patch(settings, target, config)
			unit:PatchLocal(settings, target, config)

			-- Gather preprocessor defines
			for i,v in ipairs(settings.cc.defines) do
				if not table.contains(build_info.defines, v) then
					table.insert(build_info.defines, v)
				end
			end
			-- Gather include paths
			for i,v in ipairs(settings.cc.includes) do
				local include_path = PathJoin(PathUtil.CWD(), v)
				if not table.contains(build_info.include_paths, include_path) then
					table.insert(build_info.include_paths, include_path)
				end
			end
		end
	end

	-- Restore print
	print = builtin_print

	return build_info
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

	local sorted_workspace_keys = table.keys(self.workspaces)
	local arg = ScriptArgs["workspace"]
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
					print("buildsystem: unknown workspace target '" .. k .. "'")
					print_help = true
					break
				end
			end
		end
	end

	-- Print help if anything went wrong
	if print_help then
		print("buildsystem: listing workspace targets")
		print("- 'interactive' = Interactive mode")

		for _,k in ipairs(sorted_workspace_keys) do
			print("- '" .. k .. "' = " .. self.workspaces[k].long_name)
		end
	end
end

-- -----------------------------------------------------------------
-- Function:	HandleDebugCommands
-- Description: N/A
-- -----------------------------------------------------------------
function BuildSystem:HandleDebugCommands()
	if GetScriptArgBool("debug.list-units", false) then
		print("buildsystem: listing all units")

		for path,unit in pairs(self.units) do
			io.write("- properties:")
			if unit.automatic then
				io.write(" [automatic]")
			end
			if unit.executable then
				io.write(" [executable]")
			end
			if unit.library then
				io.write(" [library]")
			end
			if unit.static_library then
				io.write(" [static library]")
			end
			if unit.dynamic_library then
				io.write(" [dynamic library]")
			end
			io.write(", path:'" .. path .. "'")
			io.write("\n")
		end

		return true
	end

	if GetScriptArgBool("debug.list-leafs", false) then
		print("buildsystem: listing leaf units")

		local leaf_units = GetLeafUnits(self.units)
		for _,path in ipairs(leaf_units) do
			local unit = self.units[path]
			io.write("- properties:")
			if unit.executable == true then
				io.write(" [executable]")
			end
			if unit.library == true then
				io.write(" [library]")
			end
			if unit.static_library == true then
				io.write(" [static library]")
			end
			if unit.dynamic_library == true then
				io.write(" [dynamic library]")
			end
			io.write(", path:'" .. path .. "'")
			io.write("\n")
		end

		return true
	end

	if GetScriptArgBool("debug.list-deps", false) then
		print("buildsystem: listing unit dependency tree")

		local function ListUnitDeps(unit, indent)
			if unit.automatic == true then
				print(indent .. unit.path)
			else
				print(indent .. unit.path .. " [leaf]")
			end
			for _,dep_path in ipairs(unit.dependencies) do
				local dep_unit = self.units[dep_path]
				ListUnitDeps(dep_unit, indent .. "| ")
			end
		end

		local leaf_units = GetLeafUnits(self.units)
		for _,path in ipairs(leaf_units) do
			local unit = self.units[path]
			ListUnitDeps(unit, "")
		end

		return true
	end

	if GetScriptArgBool("debug.list-projects", false) then
		print("buildsystem: listing all projects")

		for _,project in ipairs(self.projects) do
			local str = string.format("- project name:'%s' target unit:'%s' source:'%s' user filters:'%s'", project.name, project.target_unit and project.target_unit.path or "", project.source_path, table.concat(project.user_filters, ","))
			if project.default == true then
				str = str .. " (default)"
			end
			print(str)
		end

		return true
	end

	return false
end

-- -----------------------------------------------------------------
-- Function:	Run
-- Description: Main entry point for the build system
-- -----------------------------------------------------------------
function BuildSystem:Run()
	if GetScriptArgBool("help", false) or table.size(ScriptArgs) == 0 then
		print("buildsystem: usage: bam <argument1>=<value> <argument2>=<value> ...")
		print("- config=<name>[,<name2>,...]        // configs to build")
		print("- target=<name>[,<name2>,...]        // targets to build (omit for default target)")
		print("- unit=<name>[,<name2>,...]          // leaf units to build (omit to for all leaf units)")
		print("")
		print("- workspace=<name>[,<name2>,...]     // generate workspace (e.g. Visual Studio, VSCode). use 'interactive' for interactive mode")
		print("- workspace.cwd=1                    // use current directory as workspace root otherwise use script path (default 0)")
		print("")
		print("- debug.list-units=1                 // list all units")
		print("- debug.list-leafs=1                 // list all leaf units")
		print("- debug.list-deps=1                  // list all unit dependencies")
		print("- debug.list-projects=1              // list all projects")
		return
	end

	-- Import bam_local.lua if existing. This can be used to deoptimize units and more
	local local_script = PathJoin(PathUtil.ModulePath(), "bam_local.lua")
	if FileExists(local_script) then
		Import(local_script)
	end

	if self:HandleDebugCommands() then
		return
	end

	if ScriptArgs["workspace"] then
		self:GenerateWorkspace()
	else
		self:BuildUnits()
	end
end

-- Import workspace generators after buildsystem is defined
Import("ide/visual_studio.lua")
Import("ide/visual_studio_code.lua")