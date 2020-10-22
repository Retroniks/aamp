Import("util.lua")
Import("unit.lua")
Import("config.lua")
Import("target.lua")
Import("settingsutil.lua")
Import("generate_sln.lua")

Import("driver/driver_cl.lua")
Import("driver/driver_gcc.lua")
Import("driver/driver_clang.lua")

BuildSystem = {}
BuildSystem.path = ModulePath()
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
	local fullpath = PathJoin(ModulePath(), path)
	local unit = NewUnit(fullpath, fullpath)

	Unit = unit
	table.insert(BuildSystem.unitstack, unit)
	Import(PathJoin(unit.path, "build.lua"))
	table.remove(BuildSystem.unitstack, #BuildSystem.unitstack)
	Unit = BuildSystem.unitstack[#BuildSystem.unitstack]

	BuildSystem.units[fullpath] = unit
end

-- -----------------------------------------------------------------
-- Function:	IntermediateOutputObj
-- Description: N/A
-- -----------------------------------------------------------------
function IntermediateOutputObj(settings, input)
	local file = PathFilename(input)
	local name = PathBase(file)
	local path = GetNameFromPath(PathDir(input))
	return PathJoin(PathJoin(config.outdir, path), name)
end

-- -----------------------------------------------------------------
-- Function:	IntermediateOutputLib
-- Description: N/A
-- -----------------------------------------------------------------
function IntermediateOutputLib(settings, input)
	local path = GetNameFromPath(input)
	return PathJoin(config.outdir, path)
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
-- Function:	BuildSettings
-- Description: N/A
-- -----------------------------------------------------------------
function BuildSettings()
	for _,t in pairs(BuildSystem.targets) do
		target = t
		target.settings = NewSettings()
		for _,hook in ipairs(target.hooks) do
			hook:Execute()
		end
	end

	for _,c in pairs(BuildSystem.configs) do
		config = c
		config.settings = NewSettings()

		for _,hook in ipairs(config.hooks) do
			hook:Execute()
		end
	end
end

-- -----------------------------------------------------------------
-- Function:	BuildUnits
-- Description: N/A
-- -----------------------------------------------------------------
function BuildUnits()
	local target_names = {}
	if ScriptArgs["target"] then
		local split_targets = string.split(ScriptArgs["target"], ",")
		for _,v in ipairs(split_targets) do
			if BuildSystem.targets[v] == nil then
				print("BuildSystem: target '" .. v .. "' does not exist")
				return
			end
			table.insert(target_names, v)
		end
	else
		print("BuildSystem: no targets provided. syntax: target=<name>[,<name2>,...]")
		return
	end

	local config_names = {}
	if ScriptArgs["config"] then
		local split_configs = string.split(ScriptArgs["config"], ",")
		for _,v in ipairs(split_configs) do
			if BuildSystem.configs[v] == nil then
				print("BuildSystem: config '" .. v .. "' does not exist")
				return
			end
			table.insert(config_names, v)
		end
	else
		print("BuildSystem: no configs provided. syntax: config=<name>[,<name2>,...]")
		return
	end

	local print_units = ScriptArgs["printunits"] and ScriptArgs["printunits"] ~= "0"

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
		for _,hook in ipairs(target.hooks) do
			hook:Execute()
		end

		for _,c in ipairs(config_names) do
			config = BuildSystem.configs[c]
			config.outdir = ".bam/" .. config.name .. "/" .. target.name .. "/" .. target.settings.compiler
			config.settings = target.settings:Copy()

			for _,hook in ipairs(config.hooks) do
				hook:Execute()
			end

			for path,unit in pairs(BuildSystem.units) do
				unit:Init()
			end

			for path,unit in pairs(BuildSystem.units) do
				unit.settings = config.settings:Copy()

				if unit:IncludeInTarget(target) then
					local patch_list = BuildPatchList(unit, BuildSystem.units, target)

					if printunits then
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

local local_script = PathJoin(_bam_path, "local.lua")
if FileExists(local_script) then
	Import(local_script)
end