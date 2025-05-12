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
-- Function:	GenerateVSCodeOSS_TasksJSON
-- Description: N/A
-- -----------------------------------------------------------------
local function GenerateVSCodeOSS_TasksJSON(workspace_path, vscode_path, project)
	local file = TextWriter:Open(PathJoin(vscode_path, "tasks.json"))
	local bam_exe_path = PathUtil.BamPathFull()
	local script_path = PathUtil.ModuleFilenameFull()
	local unit_name = PathFilename(project.target_unit.path)
	local enabled_options = BuildSystem:GetEnabledOptionsString()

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
			file:Write('"options": { "cwd": "%s" },', workspace_path)
			file:Write('"group": { "kind": "build", "isDefault": %s },', tostring(is_default))
			file:Write('"presentation": { "echo": false, "clear": true, "showReuseMessage": false, "reveal": "always", "revealProblems": "onProblem" },')

			-- clang/gcc compatible problemMatcher (disabled as the Problems tab is just annoying)
			file:WriteBeginBlock('"problemMatcher": {')
			file:Write('"owner": "clang_gcc",')
			file:Write('"fileLocation": "autoDetect",')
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
-- Function:	GenerateVSCodeOSS_LaunchJSON
-- Description: N/A
-- -----------------------------------------------------------------
local function GenerateVSCodeOSS_LaunchJSON(workspace_path, vscode_path, project)
	-- Native Debug is the only debugger extension I've tested so assume that
	local debugger_type = RequestChoice("> Choose the debugger for the Native Debug extension", { "auto", "gdb", "lldb-mi" })
	if debugger_type ~= "auto" then
		print("- using debugger: " .. debugger_type)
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
			if debugger_type == "auto" then
				debugger_executable_name = GetNativeDebugExectuable(target.settings.compiler)
			else
				debugger_executable_name = debugger_type
			end

			file:WriteBeginBlock('{')
			file:Write('"name": "Run %s|%s",', config.name, target.name)
			file:Write('"preLaunchTask": "Build %s|%s",', config.name, target.name)
			file:Write('"request": "launch",')
			file:Write('"target": "%s",', PathJoin(workspace_path, execlutable_name))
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
-- Function:	GenerateVSCodeOSS_CppPropertiesJSON
-- Description: N/A
-- -----------------------------------------------------------------
local function GenerateVSCodeOSS_CppPropertiesJSON(workspace_path, vscode_path, project)
	-- Microsoft C++ plugin not supported in VSCode OSS
	os.remove(PathJoin(vscode_path, "c_cpp_properties.json"))
end

-- -----------------------------------------------------------------
-- Function:	GenerateVSCode_TasksJSON
-- Description: N/A
-- -----------------------------------------------------------------
local function GenerateVSCode_TasksJSON(workspace_path, vscode_path, project)
	local file = TextWriter:Open(PathJoin(vscode_path, "tasks.json"))
	local bam_exe_path = PathUtil.BamPathFull()
	local script_path = PathUtil.ModuleFilenameFull()
	local unit_name = PathFilename(project.target_unit.path)
	local enabled_options = BuildSystem:GetEnabledOptionsString()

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
	workspace_path,
	problem_matcher
	))

	file:Close()
end

-- -----------------------------------------------------------------
-- Function:	GenerateVSCode_LaunchJSON
-- Description: N/A
-- -----------------------------------------------------------------
local function GenerateVSCode_LaunchJSON(workspace_path, vscode_path, project)
	-- Figure out which debugger to use
	local debugger_type
	if family == "windows" then
		debugger_type = "cppvsdbg"
	else
		debugger_type = "cppdbg"
	end

	print("- using debugger: " .. debugger_type)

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
	workspace_path,
	working_directory,
	debugger_type
	))

	file:Close()
end

-- -----------------------------------------------------------------
-- Function:	GenerateVSCode_CppPropertiesJSON
-- Description: N/A
-- -----------------------------------------------------------------
local function GenerateVSCode_CppPropertiesJSON(workspace_path, vscode_path, project)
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
			local execlutable_name = project.target_unit.target_name .. target.settings.config_ext .. config.settings.config_ext
			local compiler_path = ToUnquotedString(target.settings.cc.exe_cxx)

			for i,v in ipairs(build_info.defines) do
				build_info.defines[i] = '"' .. v .. '"'
			end
			for i,v in ipairs(build_info.include_paths) do
				build_info.include_paths[i] = '"' .. v .. '"'
			end

			file:WriteBeginBlock('{')
			file:Write('"name": "%s|%s",', config.name, target.name)
			file:WriteBeginBlock('"customConfigurationVariables": {')
			file:Write('"configName": "%s",', config.name)
			file:Write('"targetName": "%s",', target.name)
			file:Write('"executableName": "%s"', execlutable_name)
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
-- Function:	GenerateVisualStudioCodeWorkspace
-- Description: N/A
-- -----------------------------------------------------------------
local function GenerateVisualStudioCodeWorkspace(workspace_path, cpp_extension_installed)
	local default_project = BuildSystem:GetDefaultProject()

	-- Create .vscode directory
	local vscode_path = PathJoin(PathUtil.ModulePath(), ".vscode")
	MakeDirectory(vscode_path)

	-- Generate JSON files
	if cpp_extension_installed then
		print("# Generating VSCode workspace with Microsoft C++ extension")

		GenerateVSCode_LaunchJSON(workspace_path, vscode_path, default_project)
		GenerateVSCode_TasksJSON(workspace_path, vscode_path, default_project)
		GenerateVSCode_CppPropertiesJSON(workspace_path, vscode_path, default_project)
	else
		print("# Generating VSCode-OSS workspace without Microsoft C++ extension")

		GenerateVSCodeOSS_LaunchJSON(workspace_path, vscode_path, default_project)
		GenerateVSCodeOSS_TasksJSON(workspace_path, vscode_path, default_project)
		GenerateVSCodeOSS_CppPropertiesJSON(workspace_path, vscode_path, default_project)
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