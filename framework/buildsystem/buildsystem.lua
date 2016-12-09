Import("buildsystem_util.lua")
Import("buildsystem_unit.lua")
Import("buildsystem_config.lua")
Import("buildsystem_target.lua")
Import("buildsystem_visualstudio.lua")

Import("drivers/driver_cl.lua")
Import("drivers/driver_gcc.lua")
Import("drivers/driver_clang.lua")

--Import("local.lua")

buildsystem = {}
buildsystem.path = ModulePath()
buildsystem.framework_path = PathJoin(buildsystem.path, "../../");
buildsystem.targets = {}
buildsystem.configs = {}
buildsystem.units = {}
buildsystem.unitstack = {}
buildsystem.deoptimizeunits = {}

-- -----------------------------------------------------------------
-- Function:	DeoptimizeUnit
-- Description: N/A
-- -----------------------------------------------------------------
function DeoptimizeUnit(config, unit_name)
	buildsystem.deoptimizeunits[config .. "_" .. unit_name] = true
end

-- -----------------------------------------------------------------
-- Function:	DeoptimizeUnit
-- Description: N/A
-- -----------------------------------------------------------------
function IsUnitDeoptimized(config, unit_name)
	return buildsystem.deoptimizeunits[config .. "_" .. unit_name] == true
end

-- -----------------------------------------------------------------
-- Function:	AddUnit
-- Description: N/A
-- -----------------------------------------------------------------
function AddUnit(path)
	local fullpath = PathJoin(ModulePath(), path)
	local unit = NewUnit(fullpath, fullpath)

	Unit = unit
	table.insert(buildsystem.unitstack, unit)
	Import(PathJoin(unit.path, "build.lua"))
	table.remove(buildsystem.unitstack, #buildsystem.unitstack)
	Unit = buildsystem.unitstack[#buildsystem.unitstack]

	buildsystem.units[fullpath] = unit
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
	for _,t in pairs(buildsystem.targets) do
		target = t
		target.settings = NewSettings()
		for _,hook in ipairs(target.hooks) do
			hook:Execute()
		end
	end

	for _,c in pairs(buildsystem.configs) do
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
		local split_targets = SplitString(ScriptArgs["target"], ",")
		for _,v in ipairs(split_targets) do
			if buildsystem.targets[v] == nil then
				print("buildsystem: target '" .. v .. "' does not exist")
				return
			end
			table.insert(target_names, v)
		end
	else
		print("buildsystem: no targets provided. syntax: target=<name>[,<name2>,...]")
		return
	end

	local config_names = {}
	if ScriptArgs["config"] then
		local split_configs = SplitString(ScriptArgs["config"], ",")
		for _,v in ipairs(split_configs) do
			if buildsystem.configs[v] == nil then
				print("buildsystem: config '" .. v .. "' does not exist")
				return
			end
			table.insert(config_names, v)
		end
	else
		print("buildsystem: no configs provided. syntax: config=<name>[,<name2>,...]")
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
		target = buildsystem.targets[t]
		target.settings = settings:Copy()
		for _,hook in ipairs(target.hooks) do
			hook:Execute()
		end

		for _,c in ipairs(config_names) do
			config = buildsystem.configs[c]
			config.outdir = ".bam/" .. config.name .. "/" .. target.name .. "/" .. target.settings.compiler
			config.settings = target.settings:Copy()

			for _,hook in ipairs(config.hooks) do
				hook:Execute()
			end

			for path,unit in pairs(buildsystem.units) do
				unit:Init()
			end

			for path,unit in pairs(buildsystem.units) do
				unit.settings = config.settings:Copy()

				if unit:IncludeInTarget(target) then
					local patch_list = BuildPatchList(unit, buildsystem.units, target)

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
						local other_unit = buildsystem.units[inc]
						other_unit:Patch(unit.settings)
					end

					unit:Patch(unit.settings)
					unit:PatchLocal(unit.settings)
				end
			end

			for path,unit in pairs(buildsystem.units) do
				if unit:IncludeInTarget(target) then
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