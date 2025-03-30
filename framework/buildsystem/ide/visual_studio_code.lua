-- -----------------------------------------------------------------
-- Function:	GenerateVSCodeOSS_TasksJSON
-- Description: N/A
-- -----------------------------------------------------------------
function GenerateVSCodeOSS_TasksJSON(name, buildinfo)
	local file = TextWriter:Open(".vscode/tasks.json")

	print("Generating file: " .. file.filename)

	file:WriteBeginBlock('{')
	file:Write('"version": "2.0.0",')
	file:WriteBeginBlock('"tasks": [')

	local configuration_count = table.size(BuildSystem.configs) * table.size(BuildSystem.targets)
	local configuration_index = 0

	for tid,target in pairs(BuildSystem.targets) do
		for cid,config in pairs(BuildSystem.configs) do
			local is_default = config.name == "debug"

			file:WriteBeginBlock('{')
			file:Write('"label": "Build %s|%s",', config.name, target.name)
			file:Write('"type": "shell",')
			file:Write('"command": "bam config=%s target=%s -s ../%s",', config.name, target.name, buildinfo.script)
			file:Write('"problemMatcher": [ "$gcc" ],')
			file:Write('"options": { "cwd": "${workspaceFolder}/workspace/" },')
			file:Write('"group": { "kind": "build", "isDefault": %s }', tostring(is_default))

			configuration_index = configuration_index + 1
			if configuration_index < configuration_count then
				file:WriteEndBlock('},')
			else
				file:WriteEndBlock('}')
			end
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
function GenerateVSCodeOSS_LaunchJSON(name, buildinfo)
	local file = TextWriter:Open(".vscode/launch.json")

	print("Generating file: " .. file.filename)

	file:WriteBeginBlock('{')
	file:Write('"version": "0.2.0",')
	file:WriteBeginBlock('"configurations": [')

	local configuration_count = table.size(BuildSystem.configs) * table.size(BuildSystem.targets)
	local configuration_index = 0

	for tid,target in pairs(BuildSystem.targets) do
		for cid,config in pairs(BuildSystem.configs) do
			local preprocess_defines, include_search_path = GenerateNMakeInfo(tid, cid)
			local execlutable = buildinfo.exe_base .. target.settings.config_ext .. config.settings.config_ext

			file:WriteBeginBlock('{')
			file:Write('"name": "Run %s|%s",', config.name, target.name)
			file:Write('"preLaunchTask": "Build %s|%s",', config.name, target.name)
			file:Write('"request": "launch",')
			file:Write('"target": "${workspaceFolder}/workspace/%s",', execlutable)
			file:Write('"arguments": "%s",', buildinfo.exe_args)
			file:Write('"type": "gdb",') --lldb-mi
			file:Write('"cwd": "${workspaceFolder}/%s",', buildinfo.working_dir)
			file:Write('"valuesFormatting": "parseText"')

			configuration_index = configuration_index + 1
			if configuration_index < configuration_count then
				file:WriteEndBlock('},')
			else
				file:WriteEndBlock('}')
			end
		end
	end

	file:WriteEndBlock(']')
	file:WriteEndBlock('}')
	file:Close()
end

-- -----------------------------------------------------------------
-- Function:	GenerateVSCode_TasksJSON
-- Description: N/A
-- -----------------------------------------------------------------
function GenerateVSCode_TasksJSON(name, buildinfo)
	local file = TextWriter:Open(".vscode/launch.json")

	print("Generating file: " .. file.filename)

	file:Write(
[[{
    "version": "2.0.0",
    "tasks": [
        {
            "label": "Build",
            "type": "shell",
            "command": "echo",
            "args": [
                "config=${command:cpptools.activeConfigName}",
                "-s",
                "../bam.lua"
            ],
            "problemMatcher": [
                "$gcc"
            ],
            "options": {
                "cwd": "${workspaceFolder}/workspace/"
            },
            "group": {
                "kind": "build",
                "isDefault": true
            }
        }
    ]
}]])

	file:Close()
end

-- -----------------------------------------------------------------
-- Function:	GenerateVSCodeOSS_CppPropertiesJSON
-- Description: N/A
-- -----------------------------------------------------------------
function GenerateVSCodeOSS_CppPropertiesJSON(name, buildinfo)
	-- Microsoft C++ plugin not supported in VSCode OSS
	os.remove(".vscode/c_cpp_properties.json")
end

-- -----------------------------------------------------------------
-- Function:	GenerateVSCode_LaunchJSON
-- Description: N/A
-- -----------------------------------------------------------------
function GenerateVSCode_LaunchJSON(name, buildinfo)
	local file = TextWriter:Open(".vscode/launch.json")

	print("Generating file: " .. file.filename)

	file:Write(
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
			"program": "${workspaceFolder}/workspace/${input:executableName}",
			"type": "cppdbg",
			"cwd": "${workspaceFolder}/source/data/"
		}
	]
}]])

	file:Close()
end

-- -----------------------------------------------------------------
-- Function:	GenerateVSCode_CppPropertiesJSON
-- Description: N/A
-- -----------------------------------------------------------------
function GenerateVSCode_CppPropertiesJSON(name, buildinfo)
	local file = TextWriter:Open(".vscode/c_cpp_properties.json")

	print("Generating file: " .. file.filename)

	file:WriteBeginBlock('{')
	file:Write('"version": 4,')
	file:WriteBeginBlock('"configurations": [')

	local configuration_count = table.size(BuildSystem.configs) * table.size(BuildSystem.targets)
	local configuration_index = 0

	for tid,target in pairs(BuildSystem.targets) do
		for cid,config in pairs(BuildSystem.configs) do
			local preprocess_defines, include_paths = GenerateNMakeInfo(tid, cid)
			local execlutable = buildinfo.exe_base .. target.settings.config_ext .. config.settings.config_ext

			for i,v in ipairs(preprocess_defines) do
				preprocess_defines[i] = '"' .. v .. '"'
			end
			for i,v in ipairs(include_paths) do
				include_paths[i] = '"' .. v .. '"'
			end

			file:WriteBeginBlock('{')
			file:Write('"name": "%s",', config.name)
			file:Write('"defines": [ %s ],', table.concat(preprocess_defines, ", "))
			file:Write('"includePath": [ %s ],', table.concat(include_paths, ", "))
			file:Write('"cStandard": "c11",')
			file:Write('"cppStandard": "c++20",')
			file:WriteBeginBlock('"customConfigurationVariables": {')
			file:Write('"executableName": "%s"', execlutable)
			file:WriteEndBlock('}')

			configuration_index = configuration_index + 1
			if configuration_index < configuration_count then
				file:WriteEndBlock('},')
			else
				file:WriteEndBlock('}')
			end
		end
	end

	file:WriteEndBlock(']')
	file:WriteEndBlock('}')
	file:Close()
end

-- -----------------------------------------------------------------
-- Function:	GenerateVisualStudioCodeFiles
-- Description: N/A
-- -----------------------------------------------------------------
function GenerateVisualStudioCodeFiles(name, buildinfo)
	local supports_ms_extensions = family == "windows"

	-- On FreeBSD only the OSS version exists but on Linux it is possible to have either version installed
	if platform == "linux" then
		io.write("Is Visual Studio Code installed with the Microsoft C++ extension? [y/n]")
		supports_ms_extensions = io.read() == "y"
	end

	MakeDirectory(".vscode")

	if supports_ms_extensions then
		print("Generating for VSCode with Microsoft extensions")

		GenerateVSCode_TasksJSON(name, buildinfo)
		GenerateVSCode_LaunchJSON(name, buildinfo)
		GenerateVSCode_CppPropertiesJSON(name, buildinfo)
	else
		print("Generating for VSCode-OSS without Microsoft extensions")

		GenerateVSCodeOSS_TasksJSON(name, buildinfo)
		GenerateVSCodeOSS_LaunchJSON(name, buildinfo)
		GenerateVSCodeOSS_CppPropertiesJSON(name, buildinfo)
	end
end