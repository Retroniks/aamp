Import("clangd.lua")

-- Options
local vscode_use_workspace_file 	= GetScriptArgBool("vscode.use_workspace", false)
local vscode_ask_project 			= GetScriptArgBool("vscode.ask_project", false)
local vscode_reveal_problems 		= GetScriptArgBool("vscode.reveal_problems", true)
local vscode_reveal_debug_console 	= GetScriptArgBool("vscode.reveal_debug_console", true)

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
	local vscode_root = PathDir(vscode_path)
	local script_pathname = PathUtil.GetRelative(vscode_root, PathUtil.GetScriptPathnameAbsolute())
	local bam_pathname = PathUtil.GetBamExecutablePathName()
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
			file:Write('"command": "%s -r sc -s %s config=%s target=%s unit=%s option=%s",', bam_pathname, script_pathname, config.name, target.name, unit_name, enabled_options)
			file:Write('"options": { "cwd": "." },')
			file:Write('"group": { "kind": "build", "isDefault": %s },', tostring(is_default))
			file:WriteBeginBlock('"presentation": {')
			file:Write('"echo": false,')
			file:Write('"clear": true,')
			file:Write('"showReuseMessage": false,')
			file:Write('"reveal": "always",')
			if vscode_reveal_problems then
				file:Write('"revealProblems": "onProblem"')
			else
				file:Write('"revealProblems": "never"')
			end
			file:WriteEndBlock('},')

			-- clang/gcc compatible "revealProblems": "onProblem"problemMatcher
			file:WriteBeginBlock('"problemMatcher": {')
			file:Write('"owner": "clang_gcc",')
			--file:Write('"fileLocation": [ "autoDetect", "$(workspaceFolder)" ],')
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
	-- This assumes using the Native Debug extension
	if not vscode_debugger_type then
		vscode_debugger_type = RequestChoice("> Choose debugger for Native Debug extension", { "auto", "gdb", "lldb-mi" })
		if vscode_debugger_type ~= "auto" then
			print("- using debugger '" .. vscode_debugger_type .. "'")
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
			local executable_pathname = PathUtil.ToAbsolute(build_info.executables[project.target_unit.path])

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
			file:Write('"target": "%s",', executable_pathname)
			file:Write('"cwd": "%s",', working_directory)
			file:Write('"type": "%s",', debugger_executable_name)
			file:Write('"valuesFormatting": "parseText",')
			if vscode_reveal_debug_console then
				file:Write('"internalConsoleOptions": "openOnSessionStart"')
			else
				file:Write('"internalConsoleOptions": "neverOpen"')
			end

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
	local vscode_root = PathDir(vscode_path)
	local script_pathname = PathUtil.GetRelative(vscode_root, PathUtil.GetScriptPathnameAbsolute())
	local bam_pathname = PathUtil.GetBamExecutablePathName()
	local unit_name = PathFilename(project.target_unit.path)
	local enabled_options = BuildSystem:GetEnabledOptionsString()
	local file = TextWriter:Open(PathJoin(vscode_path, "tasks.json"))

	-- Problem matcher
	local problem_matcher = nil
	if family == "windows" then
		problem_matcher = "$msCompile"
	else
		problem_matcher = "$gcc"
	end

	-- Reveal problems option
	local reveal_problems
	if vscode_reveal_problems then
		reveal_problems = "onProblem"
	else
		reveal_problems = "never"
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
				"-r",
				"sc",
				"-s",
				"%s",
				"config=${input:configName}",
				"target=${input:targetName}",
				"unit=%s",
				"option=%s"
			],
			"options": {
				"cwd": "."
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
				"revealProblems": "%s"
			},
			"problemMatcher": [
				"%s"
			]
		}
	]
}]],
	bam_pathname,
	script_pathname,
	unit_name,
	enabled_options,
	reveal_problems,
	problem_matcher
	))

	file:Close()
end

-- -----------------------------------------------------------------
-- Function:	GenerateVSCodeMS_Launch
-- Description: N/A
-- -----------------------------------------------------------------
local function GenerateVSCodeMS_Launch(workspace_path, vscode_path, project)
	-- Figure out which debugger to use
	local debugger_type
	if family == "windows" then
		debugger_type = "cppvsdbg"
	else
		debugger_type = "cppdbg"
	end

	print("- using debugger '" .. debugger_type .. "'")

	-- Console options
	local console_options
	if vscode_reveal_debug_console then
		console_options = "openOnSessionStart"
	else
		console_options = "neverOpen"
	end

	-- Write the launch.json file
	local file = TextWriter:Open(PathJoin(vscode_path, "launch.json"))
	local working_directory = project.target_unit:GetWorkingDirectory()

	print("- writing file: " .. file.filename)

	file:Write(string.format(
[[{
	"version": "0.2.0",
	"inputs": [
		{
			"id": "executablePathName",
			"type": "command",
			"command": "cpptools.activeConfigCustomVariable",
			"args": "executablePathName"
		}
	],
	"configurations": [
		{
			"name": "Launch",
			"preLaunchTask": "Build",
			"request": "launch",
			"program": "${input:executablePathName}",
			"cwd": "%s",
			"type": "%s",
			"internalConsoleOptions": "%s"
		}
	]
}]],
	working_directory,
	debugger_type,
	console_options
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
			local executable_pathname = PathUtil.ToAbsolute(build_info.executables[project.target_unit.path])

			for i,v in ipairs(build_info.defines) do
				build_info.defines[i] = '"' .. v .. '"'
			end
			for i,v in ipairs(build_info.include_paths) do
				build_info.include_paths[i] = '"' .. v .. '"'
			end

			file:WriteBeginBlock('{')
			file:Write('"name": "%s|%s",', config.name, target.name)
			file:WriteBeginBlock('"customConfigurationVariables": {')
			if executable_pathname then
				file:Write('"executablePathName": "%s",', executable_pathname)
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
	local module_path = PathUtil.GetScriptPath()

	print("- writing file: " .. file.filename)

	file:WriteBeginBlock('{')

	-- Folders
	local root_path = PathUtil.GetRelative(workspace_path, PathUtil.GetScriptPathAbsolute())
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
	CleanVSCodeDirectory(PathJoin(PathUtil.GetScriptPath(), ".vscode"))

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

	if vscode_use_workspace_file then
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

		if vscode_ask_project then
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
		local vscode_path = PathJoin(PathUtil.GetScriptPath(), ".vscode")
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

		if not cpp_extension_installed then
			GenerateClangdFiles(workspace_path)
		end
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