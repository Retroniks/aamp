function ModulePath()
	if ModuleFilename() then
		return PathDir(ModuleFilename())
	end
	return ""
end

function ripairs(t)
	local function ripairs_it(t,i)
		i=i-1
		local v=t[i]
		if v==nil then return v end
		return i,v
	end
	return ripairs_it, t, #t+1
end

buildsystem = {}
buildsystem.path = ModulePath()
buildsystem.framework_path = PathJoin(buildsystem.path, "../../");
buildsystem.targets = {}
buildsystem.configs = {}
buildsystem.units = {}
buildsystem.unitstack = {}

Import(PathJoin(buildsystem.path, "buildsystem_util.lua"))
Import(PathJoin(buildsystem.path, "buildsystem_unit.lua"))
Import(PathJoin(buildsystem.path, "buildsystem_config.lua"))
Import(PathJoin(buildsystem.path, "buildsystem_target.lua"))
Import(PathJoin(buildsystem.path, "buildsystem_msvc_solution.lua"))
Import(PathJoin(buildsystem.path, "drivers/driver_cl.lua"))
Import(PathJoin(buildsystem.path, "drivers/driver_gcc.lua"))
Import(PathJoin(buildsystem.path, "drivers/driver_clang.lua"))

function AddUnit(path)
	local fullpath = PathJoin(_bam_path, path)
	local name = UnitNameFromFullPath(fullpath)
	local unit = NewUnit(name, fullpath) -- abs path hack

	Unit = unit
	table.insert(buildsystem.unitstack, unit)
	Import(PathJoin(unit.path, "build.lua"))
	table.remove(buildsystem.unitstack, #buildsystem.unitstack)
	Unit = buildsystem.unitstack[#buildsystem.unitstack]

	buildsystem.units[name] = unit
end

function AddUnitsInDir(path)
	for _,path in ipairs(CollectDirs(path .. "/")) do
		if Exist(PathJoin(path, "build.lua")) then
			AddUnit(path)
		end
	end
end

function IntermediateOutput_Obj(settings, input)
	local file = PathFilename(input)
	local name = PathBase(file)
	local path = PathDir(input)

	-- Remove path to bam file
	-- FIXME: Optimize
	local subpath = _bam_path
	repeat
		local nsub
		path, nsub = string.gsub(path, subpath, "")
		subpath = PathDir(subpath)
	until nsub > 0 or string.len(subpath) == 0

	-- remove leading ../
	path = string.gsub(Path(path), "^../", "")
	-- remove leading /
	path = string.gsub(Path(path), "^/", "")

	return PathJoin(PathJoin(config.outdir, path), name .. settings.config_ext)
end

function IntermediateOutput(settings, input)
	return PathJoin(config.outdir, PathBase(PathFilename(input)) .. settings.config_ext)
end

function table.contains(table, element)
	for _, value in pairs(table) do
		if value == element then
			return true
		end
	end
	return false
end

function BuildPatchList(unit, units)
	local list = {}
	for _,inc in ipairs(unit.using_table) do
		local other_unit = units[inc]
		local sublist = BuildPatchList(other_unit, units)
		table.insert(sublist, inc)
		for _,dep in ipairs(sublist) do
			if not table.contains(list, dep) then
				table.insert(list, dep)
			end
		end
	end
	return list
end

-- -----------------------------------------------------------------
-- Function:	BuildSettingsOnly
-- Description: N/A
-- -----------------------------------------------------------------
function BuildSettingsOnly()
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
			table.insert(target_names, v)
		end
	else
		print("buildsys: no targets provided. syntax: target=<name>[,<name2>,...]")
	end

	local config_names = {}
	if ScriptArgs["config"] then
		local split_configs = SplitString(ScriptArgs["config"], ",")
		for _,v in ipairs(split_configs) do
			table.insert(config_names, v)
		end
	else
		print("buildsys: no configs provided. syntax: config=<name>[,<name2>,...]")
	end

	local settings = NewSettings()
	settings.optimize = 0
	settings.debug = 0
	settings.cc.Output = IntermediateOutput_Obj
	settings.lib.Output = IntermediateOutput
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
			config.settings.link.libpath:Add(config.outdir)

			for _,hook in ipairs(config.hooks) do
				hook:Execute()
			end

			for name,unit in pairs(buildsystem.units) do
				unit:Init()
			end

			for name,unit in pairs(buildsystem.units) do
				unit.settings = config.settings:Copy()
				local patch_list = BuildPatchList(unit, buildsystem.units)

				if false then
					print("Unit " .. name)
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

			for name,unit in pairs(buildsystem.units) do
				unit:Build()
			end
		end
	end
end
