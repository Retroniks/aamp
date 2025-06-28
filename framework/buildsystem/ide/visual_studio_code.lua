-- -----------------------------------------------------------------
-- Function:	GetNativeDebugExectuable
-- Description: N/A
-- -----------------------------------------------------------------
local function GetNativeDebugExectuable(compiler)
	if compiler == "gcc" then
		return "gdb"
	elseif compiler == "clang" then
		return "lldb-mi"
	else
		return "<no debugger available>"
	end
end

-- -----------------------------------------------------------------
-- Function:	GenerateVSCode_Settings
-- Description: N/A
-- -----------------------------------------------------------------
local function GenerateVSCode_Settings(workspace_path, vscode_path, project)
	local file = TextWriter:Open(PathJoin(vscode_path, "settings.json"))

	print("- writing file: " .. file.filename)

	file:WriteBeginBlock('{')
	file:WriteBeginBlock('"files.exclude": {')
	file:Write('"**/.*": true')
	file:WriteEndBlock('}')
	file:WriteEndBlock('}')
	file:Close()
end

-- -----------------------------------------------------------------
-- Function:	GenerateVSCodeOSS_Tasks
-- Description: N/A
-- -----------------------------------------------------------------
local function GenerateVSCodeOSS_Tasks(workspace_path, vscode_path, project)
	local workspace_path_absolute = PathUtil.GetWorkspacePathAbsolute()
	local bam_exe_path = PathUtil.GetBamExecutablePath()
	local script_path = PathUtil.GetModuleFilenameAbsolute()
	local unit_name = PathFilename(project.target_unit.path)
	local enabled_options = BuildSystem:GetEnabledOptionsString()
	local file = TextWriter:Open(PathJoin(vscode_path, "tasks.json"))

	print("- writing file: " .. file.filename)

	file:WriteBeginBlock('{')
	file:Write('"version": "2.0.0",')
	file:WriteBeginBlock('"tasks": [')

	local configuration_count = table.size(BuildSystem.configs) * table.size(BuildSystem.targets)
	local configuration_index = 0

	for _,cid in ipairs(BuildSystem.config_names) do
		local config = BuildSystem.configs[cid]
		for _,tid in ipairs(BuildSystem.target_names) do
			local target = BuildSystem.targets[tid]
			local is_default = config.name == "debug" and target.default

			file:WriteBeginBlock('{')
			file:Write('"label": "Build %s|%s",', config.name, target.name)
			file:Write('"type": "shell",')
			file:Write('"command": "%s -s %s config=%s target=%s unit=%s option=%s",', bam_exe_path, script_path, config.name, target.name, unit_name, enabled_options)
			file:Write('"options": { "cwd": "%s" },', workspace_path_absolute)
			file:Write('"group": { "kind": "build", "isDefault": %s },', tostring(is_default))
			file:Write('"presentation": { "echo": false, "clear": true, "showReuseMessage": false, "reveal": "always", "revealProblems": "onProblem" },')

			-- clang/gcc compatible problemMatcher
			file:WriteBeginBlock('"problemMatcher": {')
			file:Write('"owner": "clang_gcc",')
			file:Write(string.format('"fileLocation": [ "autoDetect", "%s" ],', workspace_path_absolute))
			file:WriteBeginBlock('"pattern": {')
			file:Write([["regexp": "^(.*):(\\d+):(\\d+):\\s+(warning|error):\\s+(.*)$", "file": 1, "line": 2, "column": 3, "severity": 4, "message": 5]])
			file:WriteEndBlock('}')
			file:WriteEndBlock('}')

			configuration_index = configuration_index + 1
			file:WriteEndBlock('}%s', configuration_index < configuration_count and ',' or '')
		end
	end

	file:WriteEndBlock(']')
	file:WriteEndBlock('}')
	file:Close()
end

-- -----------------------------------------------------------------
-- Function:	GenerateVSCodeOSS_Launch
-- Description: N/A
-- -----------------------------------------------------------------
local function GenerateVSCodeOSS_Launch(workspace_path, vscode_path, project)
	local workspace_path_absolute = PathUtil.GetWorkspacePathAbsolute()

	-- Native Debug is the only debugger extension I've tested so assume that
	if not vscode_debugger_type then
		vscode_debugger_type = RequestChoice("> Choose the debugger for the Native Debug extension", { "auto", "gdb", "lldb-mi" })
		if vscode_debugger_type ~= "auto" then
			print("- using debugger: " .. vscode_debugger_type)
		end
	end

	-- Write the launch.json file
	local file = TextWriter:Open(PathJoin(vscode_path, "launch.json"))
	local working_directory = project.target_unit:GetWorkingDirectory()

	print("- writing file: " .. file.filename)

	file:WriteBeginBlock('{')
	file:Write('"version": "0.2.0",')
	file:WriteBeginBlock('"configurations": [')

	local configuration_count = table.size(BuildSystem.configs) * table.size(BuildSystem.targets)
	local configuration_index = 0

	for _,cid in ipairs(BuildSystem.config_names) do
		local config = BuildSystem.configs[cid]
		for _,tid in ipairs(BuildSystem.target_names) do
			local target = BuildSystem.targets[tid]
			local build_info = BuildSystem:GatherBuildInfo(target, config)
			local execlutable_name = project.target_unit.target_name .. target.settings.config_ext .. config.settings.config_ext

			local debugger_executable_name = nil
			if vscode_debugger_type == "auto" then
				debugger_executable_name = GetNativeDebugExectuable(target.settings.compiler)
			else
				debugger_executable_name = vscode_debugger_type
			end

			file:WriteBeginBlock('{')
			file:Write('"name": "Run %s|%s",', config.name, target.name)
			file:Write('"preLaunchTask": "Build %s|%s",', config.name, target.name)
			file:Write('"request": "launch",')
			file:Write('"target": "%s",', PathJoin(workspace_path_absolute, execlutable_name))
			file:Write('"cwd": "%s",', working_directory)
			file:Write('"type": "%s",', debugger_executable_name)
			file:Write('"valuesFormatting": "parseText",')
			file:Write('"internalConsoleOptions": "openOnSessionStart"')

			configuration_index = configuration_index + 1
			file:WriteEndBlock('}%s', configuration_index < configuration_count and ',' or '')
		end
	end

	file:WriteEndBlock(']')
	file:WriteEndBlock('}')
	file:Close()
end

-- -----------------------------------------------------------------
-- Function:	GenerateVSCodeMS_Tasks
-- Description: N/A
-- -----------------------------------------------------------------
local function GenerateVSCodeMS_Tasks(workspace_path, vscode_path, project)
	local workspace_path_absolute = PathUtil.GetWorkspacePathAbsolute()
	local bam_exe_path = PathUtil.GetBamExecutablePath()
	local script_path = PathUtil.GetModuleFilenameAbsolute()
	local unit_name = PathFilename(project.target_unit.path)
	local enabled_options = BuildSystem:GetEnabledOptionsString()
	local file = TextWriter:Open(PathJoin(vscode_path, "tasks.json"))

	local problem_matcher = nil
	if family == "windows" then
		problem_matcher = "$msCompile"
	else
		problem_matcher = "$gcc"
	end

	print("- writing file: " .. file.filename)

	file:Write(string.format(
[[{
	"version": "2.0.0",
	"inputs": [
		{
			"id": "configName",
			"type": "command",
			"command": "cpptools.activeConfigCustomVariable",
			"args": "configName"
		},
		{
			"id": "targetName",
			"type": "command",
			"command": "cpptools.activeConfigCustomVariable",
			"args": "targetName"
		}
	],
	"tasks": [
		{
			"label": "Build",
			"type": "shell",
			"command": "%s",
			"args": [
				"-s",
				"%s",
				"config=${input:configName}",
				"target=${input:targetName}",
				"unit=%s",
				"option=%s"
			],
			"options": {
				"cwd": "%s"
			},
			"group": {
				"kind": "build",
				"isDefault": true
			},
			"presentation": {
				"echo": false,
				"clear": true,
				"showReuseMessage": false,
				"reveal": "always",
				"revealProblems": "onProblem"
			},
			"problemMatcher": [
				"%s"
			]
		}
	]
}]],
	bam_exe_path,
	script_path,
	unit_name,
	enabled_options,
	workspace_path_absolute,
	problem_matcher
	))

	file:Close()
end

-- -----------------------------------------------------------------
-- Function:	GenerateVSCodeMS_Launch
-- Description: N/A
-- -----------------------------------------------------------------
local function GenerateVSCodeMS_Launch(workspace_path, vscode_path, project)
	local workspace_path_absolute = PathUtil.GetWorkspacePathAbsolute()

	-- Figure out which debugger to use
	local vscode_debugger_type
	if family == "windows" then
		vscode_debugger_type = "cppvsdbg"
	else
		vscode_debugger_type = "cppdbg"
	end

	print("- using debugger: " .. vscode_debugger_type)

	-- Write the launch.json file
	local file = TextWriter:Open(PathJoin(vscode_path, "launch.json"))
	local working_directory = project.target_unit:GetWorkingDirectory()

	print("- writing file: " .. file.filename)

	file:Write(string.format(
[[{
	"version": "0.2.0",
	"inputs": [
		{
			"id": "executableName",
			"type": "command",
			"command": "cpptools.activeConfigCustomVariable",
			"args": "executableName"
		}
	],
	"configurations": [
		{
			"name": "Launch",
			"preLaunchTask": "Build",
			"request": "launch",
			"program": "%s/${input:executableName}",
			"cwd": "%s",
			"type": "%s",
			"internalConsoleOptions": "openOnSessionStart"
		}
	]
}]],
	workspace_path_absolute,
	working_directory,
	vscode_debugger_type
	))

	file:Close()
end

-- -----------------------------------------------------------------
-- Function:	GenerateVSCodeMS_CppProperties
-- Description: N/A
-- -----------------------------------------------------------------
local function GenerateVSCodeMS_CppProperties(workspace_path, vscode_path, project)
	local file = TextWriter:Open(PathJoin(vscode_path, "c_cpp_properties.json"))

	print("- writing file: " .. file.filename)

	file:WriteBeginBlock('{')
	file:Write('"version": 4,')
	file:WriteBeginBlock('"configurations": [')

	local configuration_count = table.size(BuildSystem.configs) * table.size(BuildSystem.targets)
	local configuration_index = 0

	for _,cid in ipairs(BuildSystem.config_names) do
		local config = BuildSystem.configs[cid]
		for _,tid in ipairs(BuildSystem.target_names) do
			local target = BuildSystem.targets[tid]
			local build_info = BuildSystem:GatherBuildInfo(target, config)
			local compiler_path = ToUnquotedString(target.settings.cc.exe_cxx)
			local executable_name = nil
			if project.target_unit then
				executable_name = project.target_unit.target_name .. target.settings.config_ext .. config.settings.config_ext
			end

			for i,v in ipairs(build_info.defines) do
				build_info.defines[i] = '"' .. v .. '"'
			end
			for i,v in ipairs(build_info.include_paths) do
				build_info.include_paths[i] = '"' .. v .. '"'
			end

			file:WriteBeginBlock('{')
			file:Write('"name": "%s|%s",', config.name, target.name)
			file:WriteBeginBlock('"customConfigurationVariables": {')
			if executable_name then
				file:Write('"executableName": "%s",', executable_name)
			end
			file:Write('"configName": "%s",', config.name)
			file:Write('"targetName": "%s"', target.name)
			file:WriteEndBlock('},')
			file:Write('"cStandard": "c11",')
			file:Write('"cppStandard": "c++20",')

			if FileExists(compiler_path) then
				file:Write('"compilerPath": "%s",', compiler_path)
			elseif FileExists(PathJoin("/usr/bin/", compiler_path)) then
				file:Write('"compilerPath": "%s",', PathJoin("/usr/bin/", compiler_path))
			elseif FileExists(PathJoin("/usr/local/bin/", compiler_path)) then
				file:Write('"compilerPath": "%s",', PathJoin("/usr/local/bin/", compiler_path))
			end

			file:Write('"defines": [ %s ],', table.concat(build_info.defines, ", "))
			file:Write('"includePath": [ %s ]', table.concat(build_info.include_paths, ", "))

			configuration_index = configuration_index + 1
			file:WriteEndBlock('}%s', configuration_index < configuration_count and ',' or '')
		end
	end

	file:WriteEndBlock(']')
	file:WriteEndBlock('}')
	file:Close()
end

-- -----------------------------------------------------------------
-- Function:	GenerateVSCode_Workspace
-- Description: N/A
-- -----------------------------------------------------------------
local function GenerateVSCode_Workspace(workspace_path)
	local default_project = BuildSystem:GetDefaultProject()
	local file = TextWriter:Open(PathJoin(workspace_path, default_project.name .. ".code-workspace"))
	local module_path = PathUtil.GetModulePath()

	print("- writing file: " .. file.filename)

	file:WriteBeginBlock('{')

	-- Folders
	local root_path = PathUtil.GetRelative(workspace_path, PathUtil.GetModulePathAbsolute())
	file:WriteBeginBlock('"folders": [')
	file:Write(string.format('{ "name": "/", "path": "%s" },', root_path))
	for _,project in ipairs(BuildSystem.projects) do
		local path = PathUtil.GetRelative(workspace_path, project.source_path)
		file:Write(string.format('{ "name": "%s", "path": "%s" },', project.name, path))
	end
	file:WriteEndBlock('],')

	-- Settings
	file:WriteBeginBlock('"settings": {')
	file:WriteBeginBlock('"files.exclude": {')
	file:Write('".*": true,')
	for _,project in ipairs(BuildSystem.projects) do
		local path = PathUtil.GetRelative(module_path, project.source_path)
		file:Write(string.format('"%s": true,', path))
	end
	file:WriteEndBlock('}')
	file:WriteEndBlock('}')

	file:WriteEndBlock('}')
	file:Close()
end

-- -----------------------------------------------------------------
-- Function:	CleanVSCodeFiles
-- Description: Cleans all .vscode directories in the project source paths
-- -----------------------------------------------------------------
local function CleanVSCodeFiles()
	local function CleanVSCodeDirectory(vscode_path)
		os.remove(PathJoin(vscode_path, "settings.json"))
		os.remove(PathJoin(vscode_path, "launch.json"))
		os.remove(PathJoin(vscode_path, "tasks.json"))
		os.remove(PathJoin(vscode_path, "c_cpp_properties.json"))
	end

	-- Clean root
	CleanVSCodeDirectory(PathJoin(PathUtil.GetModulePath(), ".vscode"))

	-- Clean projects
	for _,project in ipairs(BuildSystem.projects) do
		CleanVSCodeDirectory(PathJoin(project.source_path, ".vscode"))
	end
end

-- -----------------------------------------------------------------
-- Function:	GenerateVisualStudioCodeWorkspace
-- Description: N/A
-- -----------------------------------------------------------------
local function GenerateVisualStudioCodeWorkspace(workspace_path, cpp_extension_installed)
	if cpp_extension_installed then
		print("# Generating VSCode workspace with Microsoft C++ extension")
	else
		print("# Generating VSCode-OSS workspace without Microsoft C++ extension")
	end

	CleanVSCodeFiles()

	-- Options
	local use_workspace_file = GetScriptArgBool("vscode.use_workspace", false)
	local ask_project = GetScriptArgBool("vscode.ask_project", false)

	if use_workspace_file then
		-- Generate .vscode directory in every project root
		for _,project in ipairs(BuildSystem.projects) do
			-- Create .vscode directory
			local vscode_path = PathJoin(project.source_path, ".vscode")
			MakeDirectory(vscode_path)

			-- Generate JSON files
			if project.target_unit then
				if cpp_extension_installed then
					GenerateVSCodeMS_Launch(workspace_path, vscode_path, project)
					GenerateVSCodeMS_Tasks(workspace_path, vscode_path, project)
				else
					GenerateVSCodeOSS_Launch(workspace_path, vscode_path, project)
					GenerateVSCodeOSS_Tasks(workspace_path, vscode_path, project)
				end
			end

			if cpp_extension_installed then
				GenerateVSCodeMS_CppProperties(workspace_path, vscode_path, project)
			end
		end	

		GenerateVSCode_Workspace(workspace_path)
	else
		local target_project = BuildSystem:GetDefaultProject()

		if ask_project then
			-- Let user to select a project to build and launch
			local project_names = {}
			for _,project in ipairs(BuildSystem.projects) do
				if project.target_unit then
					table.insert(project_names, project.name)
				end
			end
			if #project_names > 1 then
				local project_name = RequestChoice("> Select project to build and launch", project_names)
				for _,p in ipairs(BuildSystem.projects) do
					if p.name == project_name then
						target_project = p
						break
					end
				end
			end
		end

		print("- target project: " .. target_project.name)

		-- Create .vscode directory
		local vscode_path = PathJoin(PathUtil.GetModulePath(), ".vscode")
		MakeDirectory(vscode_path)

		-- Generate JSON files
		if cpp_extension_installed then
			GenerateVSCodeMS_Launch(workspace_path, vscode_path, target_project)
			GenerateVSCodeMS_Tasks(workspace_path, vscode_path, target_project)
			GenerateVSCodeMS_CppProperties(workspace_path, vscode_path, target_project)
		else
			GenerateVSCodeOSS_Launch(workspace_path, vscode_path, target_project)
			GenerateVSCodeOSS_Tasks(workspace_path, vscode_path, target_project)
		end

		GenerateVSCode_Settings(workspace_path, vscode_path, target_project)
	end
end

-- -----------------------------------------------------------------
-- Function:	GenerateVisualStudioCodeWorkspace_Interactive
-- Description: N/A
-- -----------------------------------------------------------------
local function GenerateVisualStudioCodeWorkspace_Interactive(workspace_path)
	local prompt_vscode_cpp_extension = "> Is Microsoft C++ Visual Studio Code extension installed?"
	local cpp_extension_installed = Ask(prompt_vscode_cpp_extension)

	GenerateVisualStudioCodeWorkspace(workspace_path, cpp_extension_installed)
end

-- -----------------------------------------------------------------
-- Function:	GenerateVisualStudioCodeWorkspace_CppExtension
-- Description: N/A
-- -----------------------------------------------------------------
local function GenerateVisualStudioCodeWorkspace_CppExtension(workspace_path)
	GenerateVisualStudioCodeWorkspace(workspace_path, true)
end

-- -----------------------------------------------------------------
-- Function:	GenerateVisualStudioCodeWorkspace_NoCppExtension
-- Description: N/A
-- -----------------------------------------------------------------
local function GenerateVisualStudioCodeWorkspace_NoCppExtension(workspace_path)
	GenerateVisualStudioCodeWorkspace(workspace_path, false)
end

BuildSystem:AddWorkspace("vscode", "VSCode (interactive)", "Generate Microsoft Visual Studio Code workspace?", GenerateVisualStudioCodeWorkspace_Interactive)
BuildSystem:AddWorkspace("vscode-ms", "VSCode with Microsoft C++ extension", nil, GenerateVisualStudioCodeWorkspace_CppExtension)
BuildSystem:AddWorkspace("vscode-oss", "VSCode without Microsoft C++ extension", nil, GenerateVisualStudioCodeWorkspace_NoCppExtension)