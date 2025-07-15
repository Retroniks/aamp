local vs_version_string = "Visual Studio 2022"

-- -----------------------------------------------------------------
-- Function:	RandomGuid
-- Description: N/A
-- -----------------------------------------------------------------
local function RandomGuid()
	local chars = "0123456789ABCDEF"
	local pattern = "8BC9CEB8-8B4A-11D0-8D11-00A0C91BC942"
	local ret = ""

	for i = 1, #pattern do
		local c = pattern:sub(i, i)
		if c == '-' then
			ret = ret .. '-'
		else
			local x = math.random(16)
			ret = ret .. chars:sub(x, x)
		end
	end

	return ret
end

-- -----------------------------------------------------------------
-- Function:	GetDirs
-- Description: N/A
-- -----------------------------------------------------------------
local function GetDirs(path, result)
	local i = 1
	while 1 do
		local j = path:find('/', i, true)
		if not j then
			result[path] = 1
			return
		else
			result[path:sub(1, j - 1)] = 1
			i = j + 1
		end
	end
end

-- -----------------------------------------------------------------
-- Function:	GetItemType
-- Description: N/A
-- -----------------------------------------------------------------
local function GetItemType(filename)
	local exts = {
		h = 'ClInclude',
		c = 'ClCompile',
		cpp = 'ClCompile',
		rc = 'ResourceCompile',
	}
	local ext = PathFileExt(filename)
	return exts[ext] or 'CustomBuild'
end

-- -----------------------------------------------------------------
-- Function:	GenerateVisualStudioProject
-- Description: N/A
-- -----------------------------------------------------------------
local function GenerateVisualStudioProject(workspace_path, project)
	print("# Generating " .. vs_version_string .. " project: " .. project.name)

	local default_filters = { "*.h", "*.inl", "*.c", "*.cpp", "*.lua", "*.natvis", "*.re" }

	-- Collect source files
	local files = {}
	for _,filter in ipairs(default_filters) do
		table.insert(files, CollectRecursive(PathJoin(project.source_path, filter)))
	end
	if project.user_filters then
		for _,filter in ipairs(project.user_filters) do
			table.insert(files, CollectRecursive(PathJoin(project.source_path, filter)))
		end
	end
	files = TableFlatten(files)

	print("- " .. #files .. " source files collected")

	-- Write project XML file
	local vcxproj_xml = TextWriter:Open(PathJoin(workspace_path, project.name).. ".vcxproj")
	local vcxproj = {
		guid = RandomGuid(),
		name = project.name,
		build = project.target_unit ~= nil,
		filename = vcxproj_xml.filename
	}

	print("- writing file: " .. vcxproj_xml.filename)

	vcxproj_xml:Write('<?xml version="1.0" encoding="utf-8"?>')
	vcxproj_xml:WriteBeginBlock('<Project DefaultTargets="Build" xmlns="http://schemas.microsoft.com/developer/msbuild/2003">')
	vcxproj_xml:WriteBeginBlock('<ItemGroup Label="ProjectConfigurations">')
	for _,cid in ipairs(BuildSystem.config_names) do
		local config = BuildSystem.configs[cid]
		for _,tid in ipairs(BuildSystem.target_names) do
			local target = BuildSystem.targets[tid]
			vcxproj_xml:WriteBeginBlock('<ProjectConfiguration Include="%s-%s|x64">', config.name, target.name)
			vcxproj_xml:Write('<Configuration>%s-%s</Configuration>', config.name, target.name)
			vcxproj_xml:Write('<Platform>x64</Platform>', target.name)
			vcxproj_xml:WriteEndBlock('</ProjectConfiguration>')
		end
	end
	vcxproj_xml:WriteEndBlock('</ItemGroup>')

	vcxproj_xml:WriteBeginBlock('<ItemGroup>')
	for _,filepath in ipairs(files) do
		local filepath_win = PathUtil.ToWindows(PathUtil.GetRelative(workspace_path, filepath))
		local itemtype = GetItemType(filepath)
		vcxproj_xml:Write('<%s Include="%s" />', itemtype, filepath_win)
	end
	vcxproj_xml:WriteEndBlock('</ItemGroup>')

	vcxproj_xml:WriteBeginBlock('<PropertyGroup Label="Globals">')
	vcxproj_xml:Write('<VCProjectVersion>16.0</VCProjectVersion>')
	vcxproj_xml:Write('<ProjectGuid>{%s}</ProjectGuid>', vcxproj.guid)
	vcxproj_xml:Write('<Keyword>MakeFileProj</Keyword>')
	vcxproj_xml:Write('<ProjectName>%s</ProjectName>', vcxproj.name)
	vcxproj_xml:WriteEndBlock('</PropertyGroup>')

	vcxproj_xml:Write('<Import Project="$(VCTargetsPath)\\Microsoft.Cpp.Default.props" />')
	for _,cid in ipairs(BuildSystem.config_names) do
		local config = BuildSystem.configs[cid]
		for _,tid in ipairs(BuildSystem.target_names) do
			local target = BuildSystem.targets[tid]
			vcxproj_xml:WriteBeginBlock('<PropertyGroup Condition="\'$(Configuration)|$(Platform)\'==\'%s-%s|x64\'" Label="Configuration">', config.name, target.name)
			vcxproj_xml:Write('<ConfigurationType>Makefile</ConfigurationType>')
			vcxproj_xml:Write('<CharacterSet>Unicode</CharacterSet>')
			vcxproj_xml:WriteEndBlock('</PropertyGroup>')
		end
	end

	vcxproj_xml:Write('<Import Project="$(VCTargetsPath)\\Microsoft.Cpp.props" />')
	vcxproj_xml:Write('<ImportGroup Label="ExtensionSettings">')
	vcxproj_xml:Write('</ImportGroup>')

	local bam_pathname = PathUtil.GetBamExecutablePathName()
	local script_pathname = PathUtil.GetRelative(workspace_path, PathUtil.GetScriptPathnameAbsolute())
	local enabled_options = BuildSystem:GetEnabledOptionsString()

	for _,cid in ipairs(BuildSystem.config_names) do
		local config = BuildSystem.configs[cid]
		for _,tid in ipairs(BuildSystem.target_names) do
			local target = BuildSystem.targets[tid]
			local build_info = BuildSystem:GatherBuildInfo(target, config)

			vcxproj_xml:WriteBeginBlock('<PropertyGroup Condition="\'$(Configuration)|$(Platform)\'==\'%s-%s|x64\'">', cid, tid)
			vcxproj_xml:Write('<NMakePreprocessorDefinitions>%s</NMakePreprocessorDefinitions>', table.concat(build_info.defines, ";"))
			vcxproj_xml:Write('<NMakeIncludeSearchPath>%s</NMakeIncludeSearchPath>', table.concat(build_info.include_paths, ";"))

			if project.target_unit then
				-- Build commands
				local cmd_base = bam_pathname
				cmd_base = cmd_base .. " config=" .. cid
				cmd_base = cmd_base .. " target=" .. tid
				cmd_base = cmd_base .. " unit=" .. PathFilename(project.target_unit.path)
				cmd_base = cmd_base .. " option=" .. enabled_options
				cmd_base = cmd_base .. " -s " .. script_pathname .. " --win-msvc-mode"

				local cmd_build = cmd_base
				local cmd_clean = cmd_base .. " -c"
				local cmd_rebuild = cmd_base .. " -f"

				vcxproj_xml:Write('<NMakeBuildCommandLine>%s</NMakeBuildCommandLine>', cmd_build)
				vcxproj_xml:Write('<NMakeReBuildCommandLine>%s</NMakeReBuildCommandLine>', cmd_rebuild)
				vcxproj_xml:Write('<NMakeCleanCommandLine>%s</NMakeCleanCommandLine>', cmd_clean)

				-- Executable
				local executable_pathname = PathUtil.ToAbsolute(build_info.executables[project.target_unit.path])
				vcxproj_xml:Write('<NMakeOutput>%s</NMakeOutput>', executable_pathname)

				-- Debugger settings
				local working_directory = project.target_unit:GetWorkingDirectory()
				vcxproj_xml:Write('<DebuggerFlavor>WindowsLocalDebugger</DebuggerFlavor>')
				vcxproj_xml:Write('<LocalDebuggerCommand>$(NMakeOutput)</LocalDebuggerCommand>')
				vcxproj_xml:Write('<LocalDebuggerWorkingDirectory>' .. working_directory .. '</LocalDebuggerWorkingDirectory>')
				vcxproj_xml:Write('<LocalDebuggerCommandArguments></LocalDebuggerCommandArguments>')
			end

			vcxproj_xml:WriteEndBlock('</PropertyGroup>')
		end
	end

	vcxproj_xml:Write('<Import Project="$(VCTargetsPath)\\Microsoft.Cpp.targets" />') -- Cpp2
	vcxproj_xml:WriteBeginBlock('<ImportGroup Label="ExtensionTargets">')
	vcxproj_xml:WriteEndBlock('</ImportGroup>')
	vcxproj_xml:WriteEndBlock('</Project>')
	vcxproj_xml:Close()

	-- Write filters XML file
	local filters_xml = TextWriter:Open(vcxproj_xml.filename .. ".filters")

	print("- writing file: " .. filters_xml.filename)

	filters_xml:Write('<?xml version="1.0" encoding="utf-8"?>')
	filters_xml:WriteBeginBlock('<Project ToolsVersion="4.0" xmlns="http://schemas.microsoft.com/developer/msbuild/2003">')

	local dir_map = {}
	for _,file in ipairs(files) do
		local dir = PathDir(PathUtil.StripLeadingPath(project.source_path, file))
		GetDirs(dir, dir_map)
	end
	local dirs = table.keys(dir_map)

	filters_xml:WriteBeginBlock('<ItemGroup>')
	for _,dir in ipairs(dirs) do
		if dir ~= "" then
			filters_xml:WriteBeginBlock('<Filter Include="%s">', PathUtil.ToWindows(dir))
			filters_xml:Write('<UniqueIdentifier>{%s}</UniqueIdentifier>', RandomGuid())
			filters_xml:WriteEndBlock('</Filter>')
		end
	end
	filters_xml:WriteEndBlock('</ItemGroup>')
	filters_xml:WriteBeginBlock('<ItemGroup>')

	for _,filepath in ipairs(files) do
		local filepath_win = PathUtil.ToWindows(PathUtil.GetRelative(workspace_path, filepath))
		local itemtype = GetItemType(filepath)
		local dir = PathDir(PathUtil.StripLeadingPath(project.source_path, filepath))

		filters_xml:WriteBeginBlock('<%s Include="%s">', itemtype, filepath_win)
		filters_xml:Write('<Filter>%s</Filter>', PathUtil.ToWindows(dir))
		filters_xml:WriteEndBlock('</%s>', itemtype)
	end

	filters_xml:WriteEndBlock('</ItemGroup>')
	filters_xml:WriteEndBlock('</Project>')
	filters_xml:Close()

	return vcxproj
end

-- -----------------------------------------------------------------
-- Function:	GenerateVisualStudioSolution
-- Description: N/A
-- -----------------------------------------------------------------
local function GenerateVisualStudioSolution(workspace_path, vcxprojs)
	local default_project = BuildSystem:GetDefaultProject()

	print("# Generating " .. vs_version_string .. " solution: " .. default_project.name)

	local sln_xml = TextWriter:Open(PathJoin(workspace_path, default_project.name .. ".sln"))

	print("- writing file: " .. sln_xml.filename)

	sln_xml:Write('Microsoft Visual Studio Solution File, Format Version 12.00')
	sln_xml:Write('# Visual Studio 16')
	sln_xml:Write('VisualStudioVersion = 16.0.28803.352')
	sln_xml:Write('MinimumVisualStudioVersion = 10.0.40219.1')

	for _, vcxproj in ipairs(vcxprojs) do
		local project_type_guid = "8BC9CEB8-8B4A-11D0-8D11-00A0C91BC942" -- C++
		sln_xml:WriteBeginBlock('Project("{%s}") = "%s", "%s", "{%s}"', project_type_guid, vcxproj.name, PathFilename(vcxproj.filename), vcxproj.guid)
		sln_xml:WriteEndBlock('EndProject')
	end

	sln_xml:WriteBeginBlock('Global')
	sln_xml:WriteBeginBlock('GlobalSection(SolutionConfigurationPlatforms) = preSolution')

	for _,cid in ipairs(BuildSystem.config_names) do
		local config = BuildSystem.configs[cid]
		for _,tid in ipairs(BuildSystem.target_names) do
			local target = BuildSystem.targets[tid]
			sln_xml:Write('%s|%s = %s|%s', config.name, target.name, config.name, target.name)
		end
	end

	sln_xml:WriteEndBlock('EndGlobalSection')
	sln_xml:WriteBeginBlock('GlobalSection(ProjectConfigurationPlatforms) = postSolution')

	for _,vcxproj in ipairs(vcxprojs) do
		for _,cid in ipairs(BuildSystem.config_names) do
			local config = BuildSystem.configs[cid]
			for _,tid in ipairs(BuildSystem.target_names) do
				local target = BuildSystem.targets[tid]
				sln_xml:Write('{%s}.%s|%s.ActiveCfg = %s-%s|x64', vcxproj.guid, config.name, target.name, config.name, target.name)
				if vcxproj.build then --and (InTable(tid, vcxproj.platforms) or tid == 'all') then
					sln_xml:Write('{%s}.%s|%s.Build.0 = %s-%s|x64', vcxproj.guid, config.name, target.name, config.name, target.name)
				end
			end
		end
	end

	sln_xml:WriteEndBlock('EndGlobalSection')
	sln_xml:WriteBeginBlock('GlobalSection(SolutionProperties) = preSolution')
	sln_xml:Write('HideSolutionNode = FALSE')
	sln_xml:WriteEndBlock('EndGlobalSection')
	sln_xml:WriteEndBlock('EndGlobal')
	sln_xml:Close()

	print("- " .. #vcxprojs.. " projects added to solution")
end

-- -----------------------------------------------------------------
-- Function:	GenerateVisualStudioWorkspace
-- Description: N/A
-- -----------------------------------------------------------------
local function GenerateVisualStudioWorkspace(workspace_path)
	local vcxprojs = {}

	-- Generate the default project first so it appears first in the solution and thus is the startup project
	local default_project = BuildSystem:GetDefaultProject()
	if default_project then
		local vcxproj = GenerateVisualStudioProject(workspace_path, default_project)
		table.insert(vcxprojs, vcxproj)
	end

	-- Generate the rest of the projects
	for _,project in ipairs(BuildSystem.projects) do
		if project ~= default_project then
			local vcxproj = GenerateVisualStudioProject(workspace_path, project)
			table.insert(vcxprojs, vcxproj)
		end
	end

	-- Generate the solution file
	GenerateVisualStudioSolution(workspace_path, vcxprojs)
end

BuildSystem:AddWorkspace("vs", vs_version_string, "Generate Microsoft Visual Studio solution?", GenerateVisualStudioWorkspace)