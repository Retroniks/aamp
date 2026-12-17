local msvc_version = "18.0"
local msvc_version_name = "Visual Studio 2026"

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
-- Description: Generates a Visual Studio .vcxproj file
-- -----------------------------------------------------------------
local function GenerateVisualStudioProject(workspace_path, project, build_infos)
	print("# Generating " .. msvc_version_name .. " project: " .. project.name)

	local default_filters = { "*.h", "*.inl", "*.c", "*.cpp", "*.lua", "*.natvis", "*.re" }

	-- Parse solution folder from project name (e.g. "tests/testbed" -> folder="tests", short_name="testbed")
	local folder = nil
	local short_name = project.name
	local file_name = project.name:gsub("/", "-")
	local last_slash = project.name:find("/[^/]*$")
	if last_slash then
		folder = project.name:sub(1, last_slash - 1)
		short_name = project.name:sub(last_slash + 1)
	end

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
	local vcxproj_xml = TextWriter:Open(PathJoin(workspace_path, file_name).. ".vcxproj")
	local vcxproj = {
		guid = RandomGuid(),
		name = short_name,
		folder = folder,
		build = project.target_unit ~= nil,
		filename = vcxproj_xml.filename,
		default_startup = project.default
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
	vcxproj_xml:Write('<VCProjectVersion>%s</VCProjectVersion>', msvc_version)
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
	vcxproj_xml:Write('<PropertyGroup><IntDir>.vs\\intermediate\\$(MSBuildProjectName)\\$(Configuration)\\</IntDir><OutDir>$(IntDir)</OutDir></PropertyGroup>')
	vcxproj_xml:Write('<ImportGroup Label="ExtensionSettings">')
	vcxproj_xml:Write('</ImportGroup>')

	local bam_pathname = PathUtil.GetBamExecutablePathName()
	local script_pathname = PathUtil.GetRelative(workspace_path, PathUtil.GetScriptPathnameAbsolute())
	local enabled_options = BuildSystem:GetEnabledOptionsString()

	for _,cid in ipairs(BuildSystem.config_names) do
		local config = BuildSystem.configs[cid]
		for _,tid in ipairs(BuildSystem.target_names) do
			local target = BuildSystem.targets[tid]
			local build_info = build_infos[cid][tid]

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
				local executable_pathname = PathJoin(PathUtil.GetWorkspacePathAbsolute(), build_info.executables[project.target_unit.path])
				vcxproj_xml:Write('<NMakeOutput>%s</NMakeOutput>', executable_pathname)

				-- Debugger settings
				local working_directory = project.target_unit:GetWorkingDirectory()
				vcxproj_xml:Write('<DebuggerFlavor>WindowsLocalDebugger</DebuggerFlavor>')
				vcxproj_xml:Write('<LocalDebuggerCommand>$(NMakeOutput)</LocalDebuggerCommand>')
				vcxproj_xml:Write('<LocalDebuggerCommandArguments></LocalDebuggerCommandArguments>')
				vcxproj_xml:Write('<LocalDebuggerEnvironment>PATH=%%PATH%%;%s</LocalDebuggerEnvironment>', table.concat(target.settings.debugger_envs, ";"))
				vcxproj_xml:Write('<LocalDebuggerWorkingDirectory>%s</LocalDebuggerWorkingDirectory>', working_directory)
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
-- Function:	WriteProject
-- Description: Helper to write a single project element
-- -----------------------------------------------------------------
local function WriteProject(xml, vcxproj)
	if vcxproj.default_startup then
		xml:WriteBeginBlock('<Project DefaultStartup="true" Path="%s" Id="%s">', PathFilename(vcxproj.filename), vcxproj.guid)
	else
		xml:WriteBeginBlock('<Project Path="%s" Id="%s">', PathFilename(vcxproj.filename), vcxproj.guid)
	end
	for _,cid in ipairs(BuildSystem.config_names) do
		local config = BuildSystem.configs[cid]
		for _,tid in ipairs(BuildSystem.target_names) do
			local target = BuildSystem.targets[tid]
			xml:Write('<BuildType Solution="%s|%s" Project="%s-%s" />', config.name, target.name, config.name, target.name)
		end
	end
	xml:Write('<Platform Project="x64" />')
	if not vcxproj.build then
		xml:Write('<Build Project="false" />')
	end
	xml:WriteEndBlock('</Project>')
end

-- -----------------------------------------------------------------
-- Function:	GenerateVisualStudioSolution
-- Description: Generates a Visual Studio .slnx file (VS2026 format)
-- -----------------------------------------------------------------
local function GenerateVisualStudioSolution(workspace_path, vcxprojs)
	local name = BuildSystem:GetWorkspaceName()

	print("# Generating " .. msvc_version_name .. " solution: " .. name)

	local slnx_xml = TextWriter:Open(PathJoin(workspace_path, name .. ".slnx"))

	print("- writing file: " .. slnx_xml.filename)

	slnx_xml:WriteBeginBlock('<Solution>')

	-- Write configurations (separate BuildType and Platform elements)
	slnx_xml:WriteBeginBlock('<Configurations>')
	for _,cid in ipairs(BuildSystem.config_names) do
		local config = BuildSystem.configs[cid]
		slnx_xml:Write('<BuildType Name="%s" />', config.name)
	end
	for _,tid in ipairs(BuildSystem.target_names) do
		local target = BuildSystem.targets[tid]
		slnx_xml:Write('<Platform Name="%s" />', target.name)
	end
	slnx_xml:WriteEndBlock('</Configurations>')

	-- Group projects by solution folder
	local folders = {}			-- ordered list of unique folder names
	local folder_projects = {}	-- folder name -> ordered list of vcxprojs
	local root_projects = {}	-- projects without a folder

	for _, vcxproj in ipairs(vcxprojs) do
		if vcxproj.folder then
			if not table.contains(folders, vcxproj.folder) then
				table.insert(folders, vcxproj.folder)
				folder_projects[vcxproj.folder] = {}
			end
			table.insert(folder_projects[vcxproj.folder], vcxproj)
		else
			table.insert(root_projects, vcxproj)
		end
	end

	-- Write root-level projects (no folder)
	for _, vcxproj in ipairs(root_projects) do
		WriteProject(slnx_xml, vcxproj)
	end

	-- Write folder-grouped projects
	for _, folder in ipairs(folders) do
		slnx_xml:WriteBeginBlock('<Folder Name="/%s/">', folder)
		for _, vcxproj in ipairs(folder_projects[folder]) do
			WriteProject(slnx_xml, vcxproj)
		end
		slnx_xml:WriteEndBlock('</Folder>')
	end

	slnx_xml:WriteEndBlock('</Solution>')
	slnx_xml:Close()

	print("- " .. #vcxprojs.. " projects added to solution")
end

-- -----------------------------------------------------------------
-- Function:	GenerateVisualStudioWorkspace
-- Description: N/A
-- -----------------------------------------------------------------
local function GenerateVisualStudioWorkspace(workspace_path)
	local build_infos = BuildSystem:GatherBuildInfos()

	-- Generate projects
	local vcxprojs = {}
	for _,project in ipairs(BuildSystem.projects) do
		local vcxproj = GenerateVisualStudioProject(workspace_path, project, build_infos)
		table.insert(vcxprojs, vcxproj)
	end

	-- Generate solution
	GenerateVisualStudioSolution(workspace_path, vcxprojs)
end

BuildSystem:AddWorkspace("vs", msvc_version_name, "Generate Microsoft Visual Studio solution?", GenerateVisualStudioWorkspace)
