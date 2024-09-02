-- -----------------------------------------------------------------
-- Function:	WriteLine
-- Description: N/A
-- -----------------------------------------------------------------
local function WriteLine(f, fmt, ...)
	f:write(string.format( fmt .. '\n', ... ))
end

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
		local j = path:find( '/', i, true )
		if not j then
			result[ path ] = 1
			return
		else
			result[ path:sub( 1, j - 1 ) ] = 1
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
	local ext = PathFileExt( filename )
	return exts[ ext ] or 'CustomBuild'
end

-- -----------------------------------------------------------------
-- Function:	GenerateNMakeInfo
-- Description: N/A
-- -----------------------------------------------------------------
function GenerateNMakeInfo(target_name, config_name)
	target = BuildSystem.targets[target_name]
	config = BuildSystem.configs[config_name]

	target.settings = NewSettings()
	target.settings.config_ext = ""
	for _,hook in ipairs(target.hooks) do
		hook:Execute()
	end

	config.outdir = ".bam/"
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

			for _,inc in ripairs(patch_list) do
				local other_unit = BuildSystem.units[inc]
				other_unit:Patch(unit.settings)
			end

			unit:Patch(unit.settings)
			unit:PatchLocal(unit.settings)
		end
	end

	local set_defines = {}
	local set_include_paths = {}

	for path,unit in pairs(BuildSystem.units) do
		for s in TableWalk(unit.settings.cc.defines) do
			set_defines[s] = 1
		end
		for s in TableWalk(unit.settings.cc.includes) do
			set_include_paths[s] = 1
		end
	end

	local preprocess_defines = ""
	for k,_ in pairs(set_defines) do
		preprocess_defines = preprocess_defines .. k .. ";"
	end

	local include_search_path = ""
	for k,_ in pairs(set_include_paths) do
		include_search_path = include_search_path .. k .. ";"
	end

	return preprocess_defines, include_search_path
end

-- -----------------------------------------------------------------
-- Function:	GenerateVisualStudioProject
-- Description: N/A
-- -----------------------------------------------------------------
function GenerateVisualStudioProject(name, source_path, user_filters, buildinfo)
	local default_filters = { "*.h", "*.inl", "*.c", "*.cpp", "*.lua", "*.natvis", "*.re" }
	local filename = name .. ".vcxproj"

	-- make path relative to bam file
	source_path = PathJoin(ModulePath(), source_path)

	project = {}
	project["guid"] = RandomGuid()
	project["name"] = name
	project["filename"] = filename

	print('Generating Visual Studio project: ' .. filename)

	-- create project
	local vcxproj = io.open(filename, 'w')

	local files = {}
	for _,filter in pairs(default_filters) do
		table.insert(files, CollectRecursive(PathJoin(source_path, filter)))
	end
	for _,filter in pairs(user_filters) do
		table.insert(files, CollectRecursive(PathJoin(source_path, filter)))
	end
	files = TableFlatten(files)

	WriteLine( vcxproj, '<?xml version="1.0" encoding="utf-8"?>' )
	WriteLine( vcxproj, '<Project DefaultTargets="Build" xmlns="http://schemas.microsoft.com/developer/msbuild/2003">' )
	WriteLine( vcxproj, '  <ItemGroup Label="ProjectConfigurations">' )
	for cid,config in pairs(BuildSystem.configs) do
		for tid,target in pairs(BuildSystem.targets) do
			WriteLine( vcxproj, '    <ProjectConfiguration Include="%s-%s|x64">', config.name, target.name )
			WriteLine( vcxproj, '      <Configuration>%s-%s</Configuration>', config.name, target.name )
			WriteLine( vcxproj, '      <Platform>x64</Platform>', target.name )
			WriteLine( vcxproj, '    </ProjectConfiguration>' )
		end
	end
	WriteLine( vcxproj, '  </ItemGroup>' )

	WriteLine( vcxproj, '  <ItemGroup>' )
	for _,filepath in pairs( files ) do
		local filepathw = WinPath( PathJoin( "", filepath ) )
		local itemtype = GetItemType( filepath )
		WriteLine( vcxproj, '    <%s Include="%s" />', itemtype, filepathw )
	end
	WriteLine( vcxproj, '  </ItemGroup>	' )

	WriteLine( vcxproj, '  <PropertyGroup Label="Globals">' )
	WriteLine( vcxproj, '    <VCProjectVersion>16.0</VCProjectVersion>' )
	WriteLine( vcxproj, '    <ProjectGuid>{%s}</ProjectGuid>', project['guid'] )
	WriteLine( vcxproj, '    <Keyword>MakeFileProj</Keyword>' )
	WriteLine( vcxproj, '    <ProjectName>%s</ProjectName>', project['name'] )
	WriteLine( vcxproj, '  </PropertyGroup>' )

	WriteLine( vcxproj, '  <Import Project="$(VCTargetsPath)\\Microsoft.Cpp.Default.props" />' )
	for cid,config in pairs(BuildSystem.configs) do
		for tid,target in pairs(BuildSystem.targets) do
			WriteLine( vcxproj, '  <PropertyGroup Condition="\'$(Configuration)|$(Platform)\'==\'%s-%s|x64\'" Label="Configuration">', config.name, target.name )
			WriteLine( vcxproj, '    <ConfigurationType>Makefile</ConfigurationType>' )
			WriteLine( vcxproj, '    <CharacterSet>Unicode</CharacterSet>' )
			WriteLine( vcxproj, '  </PropertyGroup>' )
		end
	end

	WriteLine( vcxproj, '  <Import Project="$(VCTargetsPath)\\Microsoft.Cpp.props" />' )
	WriteLine( vcxproj, '  <ImportGroup Label="ExtensionSettings">' )
	WriteLine( vcxproj, '  </ImportGroup>' )

	if buildinfo then
		project['build'] = buildinfo.build

		local bam_path = WinPath(PathJoin(ModulePath(), buildinfo["bam"]))
		local bam_script_path = WinPath(PathJoin(ModulePath(), buildinfo["script"]))

		local working_dir = "$(ProjectDir)"
		if buildinfo["working_dir"] then
			working_dir = WinPath(PathJoin(ModulePath(), buildinfo["working_dir"]))
		end

		for tid,target in pairs(BuildSystem.targets) do
			for cid,config in pairs(BuildSystem.configs) do
				local preprocess_defines, include_search_path = GenerateNMakeInfo(tid, cid)
		
				local cmd_base = bam_path .. " config=" .. cid .. " target=" .. tid .. " -s " .. bam_script_path .. " --win-msvc-mode " .. buildinfo.bam_args
				local cmd_build = cmd_base
				local cmd_clean = cmd_base .. " -c"
				local cmd_rebuild = cmd_base .. " -f"

				WriteLine( vcxproj, '  <PropertyGroup Condition="\'$(Configuration)|$(Platform)\'==\'%s-%s|x64\'">', cid, tid )
				WriteLine( vcxproj, '    <NMakeBuildCommandLine>%s</NMakeBuildCommandLine>', cmd_build )
				WriteLine( vcxproj, '    <NMakeReBuildCommandLine>%s</NMakeReBuildCommandLine>', cmd_rebuild )
				WriteLine( vcxproj, '    <NMakeCleanCommandLine>%s</NMakeCleanCommandLine>', cmd_clean )
				WriteLine( vcxproj, '    <NMakePreprocessorDefinitions>%s</NMakePreprocessorDefinitions>', preprocess_defines )
				WriteLine( vcxproj, '    <NMakeIncludeSearchPath>%s</NMakeIncludeSearchPath>', include_search_path )

				-- add output info
				local output_path = WinPath(buildinfo["exe_base"] .. target.settings.config_ext .. config.settings.config_ext .. ".exe")
				WriteLine(vcxproj, '    <NMakeOutput>%s</NMakeOutput>', "$(ProjectDir)" .. output_path)

				-- add debug setup
				WriteLine( vcxproj, '    <DebuggerFlavor>WindowsLocalDebugger</DebuggerFlavor>' )
				WriteLine( vcxproj, '    <LocalDebuggerCommand>$(NMakeOutput)</LocalDebuggerCommand>' )
				WriteLine( vcxproj, '    <LocalDebuggerWorkingDirectory>' .. working_dir .. '</LocalDebuggerWorkingDirectory>' )
				WriteLine( vcxproj, '    <LocalDebuggerCommandArguments>' .. buildinfo["exe_args"] .. '</LocalDebuggerCommandArguments>' )	-- TODO: hardcoded for game debugging
				WriteLine( vcxproj, '  </PropertyGroup>' )
			end
		end
	end

	--[[
	for cid,config in pairs(BuildSystem.configs) do
		for tid,target in pairs(BuildSystem.targets) do
			local cn = get_config_name( cid, pid, platforms )
			WriteLine( vcxproj, '  <ItemDefinitionGroup Condition="\'$(Configuration)|$(Platform)\'==\'%s\'">', cn.combined )
			if pid == 'xenon' then
				WriteLine( vcxproj, '    <Deploy>' )
				WriteLine( vcxproj, '      <DeploymentType>CopyToHardDrive</DeploymentType>' )
				WriteLine( vcxproj, '    </Deploy>' )
			end
			WriteLine( vcxproj, '  </ItemDefinitionGroup>' )
		end
	end
	]]--

	WriteLine( vcxproj, '  <Import Project="$(VCTargetsPath)\\Microsoft.Cpp.targets" />' )		-- Cpp2
	WriteLine( vcxproj, '  <ImportGroup Label="ExtensionTargets">' )
	WriteLine( vcxproj, '  </ImportGroup>' )
	WriteLine( vcxproj, '</Project>' )

	vcxproj:close()

	-- create project "filters" file
	local filters = io.open(project['filename'] .. '.filters', 'w')

	WriteLine(filters, '<?xml version="1.0" encoding="utf-8"?>')
	WriteLine(filters, '<Project ToolsVersion="4.0" xmlns="http://schemas.microsoft.com/developer/msbuild/2003">')

	local filterPathStart = 2 + #PathJoin(source_path, "")
	local dirs = {}
	for _,filepath in pairs(files) do
		local dir = PathDir(filepath:sub(filterPathStart))
		GetDirs(dir, dirs)
	end

	WriteLine(filters, '  <ItemGroup>')
	for dir,_ in pairs(dirs) do
		if dir ~= "" then
			WriteLine(filters, '    <Filter Include="%s">', WinPath(dir))
			WriteLine(filters, '      <UniqueIdentifier>{%s}</UniqueIdentifier>', RandomGuid())
			WriteLine(filters, '    </Filter>')
		end
	end
	WriteLine(filters, '  </ItemGroup>')
	WriteLine(filters, '  <ItemGroup>')

	for _,filepath in pairs(files) do
		local itemtype = GetItemType(filepath)
		local dir = PathDir(filepath:sub(filterPathStart))

		WriteLine(filters, '    <%s Include="%s">', itemtype, WinPath(filepath))
		WriteLine(filters, '      <Filter>%s</Filter>', WinPath(dir))
		WriteLine(filters, '    </%s>', itemtype)
	end

	WriteLine(filters, '  </ItemGroup>')
	WriteLine(filters, '</Project>')

	filters:close()

	print("> Added " .. #files .. " files to project")

	return project
end

-- -----------------------------------------------------------------
-- Function:	GenerateVisualStudioSolution
-- Description: N/A
-- -----------------------------------------------------------------
function GenerateVisualStudioSolution(name, projects)
	local filename = name .. ".sln"
	local sln = io.open( filename, 'w' )

	print("Generating Visual Studio solution: " .. filename)

	WriteLine( sln, 'Microsoft Visual Studio Solution File, Format Version 12.00' )
	WriteLine( sln, '# Visual Studio 16' )
	WriteLine( sln, 'VisualStudioVersion = 16.0.28803.352' )
	WriteLine( sln, 'MinimumVisualStudioVersion = 10.0.40219.1' )

	for _, project in pairs( projects ) do
		local project_type_guid = "8BC9CEB8-8B4A-11D0-8D11-00A0C91BC942" -- C++
		WriteLine( sln, 'Project("{%s}") = "%s", "%s", "{%s}"', project_type_guid, project['name'], project['filename'], project['guid'] )
		WriteLine( sln, 'EndProject' )
	end

	WriteLine( sln, 'Global' )
	WriteLine( sln, '	GlobalSection(SolutionConfigurationPlatforms) = preSolution' )

	for cid,config in pairs(BuildSystem.configs) do
		for tid,target in pairs(BuildSystem.targets) do
			WriteLine( sln, '		%s|%s = %s|%s', config.name, target.name, config.name, target.name )
		end
	end

	WriteLine( sln, '	EndGlobalSection' )
	WriteLine( sln, '	GlobalSection(ProjectConfigurationPlatforms) = postSolution' )

	for _,project in pairs(projects) do
		for cid,config in pairs(BuildSystem.configs) do
			for tid,target in pairs(BuildSystem.targets) do
				WriteLine( sln, '		{%s}.%s|%s.ActiveCfg = %s-%s|x64', project['guid'], config.name, target.name, config.name, target.name )
				if project['build'] then --and ( InTable( tid, project['platforms'] ) or tid == 'all' ) then
					WriteLine( sln, '		{%s}.%s|%s.Build.0 = %s-%s|x64', project['guid'], config.name, target.name, config.name, target.name )
				end
			end
		end
	end

	WriteLine( sln, '	EndGlobalSection' )
	WriteLine( sln, '	GlobalSection(SolutionProperties) = preSolution' )
	WriteLine( sln, '		HideSolutionNode = FALSE' )
	WriteLine( sln, '	EndGlobalSection' )
	WriteLine( sln, 'EndGlobal' )

	sln:close()

	print("> Added " .. #projects.. " projects to solution")
end