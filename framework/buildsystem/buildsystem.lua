Import("unit.lua")
Import("config.lua")
Import("target.lua")
Import("project.lua")

Import("util/util.lua")
Import("util/path.lua")
Import("util/settings.lua")
Import("util/textwriter.lua")
Import("util/language_ext.lua")

Import("driver/driver_cl.lua")
Import("driver/driver_gcc.lua")
Import("driver/driver_clang.lua")

Import("ide/visual_studio.lua")
Import("ide/visual_studio_code.lua")

BuildSystem = {}
BuildSystem.path = PathUtil.ModulePath()
BuildSystem.units = {}
BuildSystem.targets = {}
BuildSystem.configs = {}
BuildSystem.unitstack = {}
BuildSystem.deoptimized_units = {}

-- -----------------------------------------------------------------
-- Function:	DeoptimizeUnit
-- Description: N/A
-- -----------------------------------------------------------------
function DeoptimizeUnit(config, unit_name)
	BuildSystem.deoptimized_units[config .. "_" .. unit_name] = true
end

-- -----------------------------------------------------------------
-- Function:	DeoptimizeUnit
-- Description: N/A
-- -----------------------------------------------------------------
function IsUnitDeoptimized(config, unit_name)
	return BuildSystem.deoptimized_units[config .. "_" .. unit_name] == true
end

-- -----------------------------------------------------------------
-- Function:	AddUnit
-- Description: N/A
-- -----------------------------------------------------------------
function AddUnit(path)
	local fullpath = PathJoin(PathUtil.ModulePath(), path)
	local unit = NewUnit(fullpath, fullpath)

	Unit = unit
	table.insert(BuildSystem.unitstack, unit)
	Import(PathJoin(unit.path, "build.lua"))
	table.remove(BuildSystem.unitstack, #BuildSystem.unitstack)
	Unit = BuildSystem.unitstack[#BuildSystem.unitstack]

	BuildSystem.units[fullpath] = unit

	return unit
end

-- -----------------------------------------------------------------
-- Function:	IntermediateOutputObj
-- Description: N/A
-- -----------------------------------------------------------------
function IntermediateOutputObj(settings, input)
	local objbasepath = PathJoin(config.outdir, "obj")
	local objpath = PathUtil.StripLeadingModulePath(PathDir(input))
	local filename = PathFilename(input)
	local name = PathBase(filename)
	return PathJoin(PathJoin(objbasepath, objpath), name)
end

-- -----------------------------------------------------------------
-- Function:	IntermediateOutputLib
-- Description: N/A
-- -----------------------------------------------------------------
function IntermediateOutputLib(settings, input)
	local libbasepath = PathJoin(config.outdir, "lib")
	local libpath = PathUtil.StripLeadingModulePath(input)
	return PathJoin(libbasepath, libpath)
end

-- -----------------------------------------------------------------
-- Function:	IntermediateOutput
-- Description: N/A
-- -----------------------------------------------------------------
function IntermediateOutput(settings, input)
	return PathJoin(config.outdir, PathBase(PathFilename(input)) .. settings.config_ext)
end

-- -----------------------------------------------------------------
-- Function:	BuildPatchList
-- Description: N/A
-- -----------------------------------------------------------------
function BuildPatchList(unit, units, target)
	local list = {}
	for _,inc in ipairs(unit.using_table) do
		local other_unit = units[inc]
		if other_unit:IncludeInTarget(target) then
			local sublist = BuildPatchList(other_unit, units, target)
			table.insert(sublist, inc)
			for _,dep in ipairs(sublist) do
				if not table.contains(list, dep) then
					table.insert(list, dep)
				end
			end
		end
	end
	return list
end

-- -----------------------------------------------------------------
-- Function:	BuildUnits
-- Description: N/A
-- -----------------------------------------------------------------
function BuildUnits()
	local verbose = GetScriptArgBool("build.verbose", false)

	local target_names = {}
	if ScriptArgs["target"] then
		local split_targets = string.split(ScriptArgs["target"], ",")
		for _,v in ipairs(split_targets) do
			if BuildSystem.targets[v] == nil then
				print("buildsystem: target '" .. v .. "' does not exist")
				return
			end
			table.insert(target_names, v)
		end
	elseif table.size(BuildSystem.targets) == 1 then
		for k,v in pairs(BuildSystem.targets) do
			table.insert(target_names, k)
			print("buildsystem: using default target '" .. k .. "'")
		end
	else
		print("buildsystem: no targets provided. syntax: target=<name>[,<name2>,...]")
		return
	end

	local config_names = {}
	if ScriptArgs["config"] then
		local split_configs = string.split(ScriptArgs["config"], ",")
		for _,v in ipairs(split_configs) do
			if BuildSystem.configs[v] == nil then
				print("buildsystem: config '" .. v .. "' does not exist")
				return
			end
			table.insert(config_names, v)
		end
	else
		print("buildsystem: no configs provided. syntax: config=<name>[,<name2>,...]")
		return
	end

	print("buildsystem: building " .. table.size(BuildSystem.units) .. " units")

	local settings = NewSettings()
	settings.optimize = 0
	settings.debug = 0
	settings.cc.Output = IntermediateOutputObj
	settings.lib.Output = IntermediateOutputLib
	settings.link.Output = IntermediateOutput
	settings.dll.Output = IntermediateOutput

	for _,t in ipairs(target_names) do
		target = BuildSystem.targets[t]
		target.settings = settings:Copy()
		target.settings.config_ext = ""

		for _,hook in ipairs(target.hooks) do
			hook:Execute()
		end

		for _,c in ipairs(config_names) do
			config = BuildSystem.configs[c]
			config.outdir = ".bam/" .. config.name .. "/" .. target.name .. "/" .. target.settings.compiler
			config.settings = target.settings:Copy()
			config.settings.config_ext = ""

			for _,hook in ipairs(config.hooks) do
				hook:Execute()
			end

			for path,unit in pairs(BuildSystem.units) do
				unit:Init()
			end

			for path,unit in pairs(BuildSystem.units) do
				unit.settings = config.settings:Copy()
				unit.settings.config_ext = target.settings.config_ext .. config.settings.config_ext

				if unit:IncludeInTarget(target) then
					local patch_list = BuildPatchList(unit, BuildSystem.units, target)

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
						local other_unit = BuildSystem.units[inc]
						other_unit:Patch(unit.settings)
					end

					unit:Patch(unit.settings)
					unit:PatchLocal(unit.settings)
				end
			end

			for path,unit in pairs(BuildSystem.units) do
				if unit:RequireBuild() and unit:IncludeInTarget(target) then
					unit:Build()
				end
			end
		end
	end
end

-- -----------------------------------------------------------------
-- Function:	GenerateBuildInfo
-- Description: N/A
-- -----------------------------------------------------------------
function GenerateBuildInfo(target_name, config_name)
	target = BuildSystem.targets[target_name]
	config = BuildSystem.configs[config_name]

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
	for path,unit in pairs(BuildSystem.units) do
		unit:Init()
	end

	-- Patch units
	for path,unit in pairs(BuildSystem.units) do
		unit.settings = config.settings:Copy()
		unit.settings.config_ext = target.settings.config_ext .. config.settings.config_ext

		if unit:IncludeInTarget(target) then
			local patch_list = BuildPatchList(unit, BuildSystem.units, target)

			for _,inc in ripairs(patch_list) do
				local other_unit = BuildSystem.units[inc]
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

	for path,unit in pairs(BuildSystem.units) do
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
-- Function:	GetWorkspacePath
-- Description: N/A
-- -----------------------------------------------------------------
function GetWorkspacePath()
	if GetScriptArgBool("workspace.cwd", false) then
		return PathJoin(PathUtil.CWD(), ".workspace")
	else
		return PathJoin(PathUtil.ModulePathFull(), ".workspace")
	end
end

-- -----------------------------------------------------------------
-- Function:	GenerateWorkspace
-- Description: N/A
-- -----------------------------------------------------------------
function GenerateWorkspace()
	local question_generate_vs = "> Generate Microsoft Visual Studio solution?"
	local question_generate_vscode = "> Generate Microsoft Visual Studio Code workspace?"
	local question_vscode_cpp_extension = "> Is Microsoft C++ Visual Studio Code extension installed?"

	local workspace_path = GetWorkspacePath()
	MakeDirectory(workspace_path)

	print("buildsystem: generating workspace in '" .. workspace_path .. "':")

	local workspace_target_arg = ScriptArgs["workspace.generate"]
	local workspace_targets = string.split(workspace_target_arg, ",")

	-- Handle interactive mode
	if workspace_target_arg == "interactive" or workspace_target_arg == "" then
		workspace_targets = {}
		if Ask(question_generate_vs) then
			table.insert(workspace_targets, "vs")
		end
		if Ask(question_generate_vscode) then
			table.insert(workspace_targets, "vscode")
		end
	end

	-- Generate workspaces
	for _,workspace_target in ipairs(workspace_targets) do
		if workspace_target == "vs" then
			GenerateVisualStudioWorkspace(workspace_path)
		elseif workspace_target == "vscode" then
			local cpp_extension_installed = Ask(question_vscode_cpp_extension)
			GenerateVisualStudioCodeWorkspace(workspace_path, cpp_extension_installed)
		elseif workspace_target == "vscode-ms" then
			GenerateVisualStudioCodeWorkspace(workspace_path, true)
		elseif workspace_target == "vscode-oss" then
			GenerateVisualStudioCodeWorkspace(workspace_path, false)
		else
			print("> unknown workspace target '" .. workspace_target .. "'. supported targets are 'vs', 'vscode', 'vscode-ms', 'vscode-oss'")
			print("  or use 'interactive' to generate all workspaces")
			print("  no workspace generated")
			return
		end
	end
end

-- -----------------------------------------------------------------
-- Function:	RunBuildSystem
-- Description: N/A
-- -----------------------------------------------------------------
function RunBuildSystem()
	if ScriptArgs["workspace.generate"] ~= nil then
		GenerateWorkspace()
	else
		BuildUnits()
	end
end