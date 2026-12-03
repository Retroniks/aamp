-- -----------------------------------------------------------------
-- Function:	CleanCompilerPath
-- Description: Removes the path from the compiler command
-- -----------------------------------------------------------------
local function CleanCompilerPath(command)
	local compiler_path, rest_of_args

	-- 1. Parse the command to separate the executable from the arguments
	if command:sub(1, 1) == '"' then
		-- Case: Quoted path (e.g., "C:\Program Files\...")
		-- Pattern: ^"(.-)" matches starting quote, captures content non-greedily, closing quote
		-- (.*) captures everything else
		compiler_path, rest_of_args = command:match('^"(.-)"(.*)')
	else
		-- Case: Unquoted path or simple command (e.g., C:\LLVM\bin\clang.exe or clang-cl)
		-- Pattern: ^([^%s]+) captures all characters until the first space
		compiler_path, rest_of_args = command:match('^([^%s]+)(.*)')
	end

	-- Safety check: if regex failed, return original
	if not compiler_path then
		return command
	end

	-- 2. Strip the directory from the compiler path
	-- Pattern: matches any sequence followed by a slash or backslash,
	-- captures the filename at the end.
	local filename = compiler_path:match(".*[/\\]([^/\\]+)$")

	-- If no path separators were found, the compiler_path is already just the filename
	filename = filename or compiler_path

	-- 3. Recombine
	return filename .. rest_of_args
end

-- -----------------------------------------------------------------
-- Function:	FindClangTarget
-- Description: Finds the first target that uses clang as the compiler
-- -----------------------------------------------------------------
local function FindClangTarget()
	for _,tid in ipairs(BuildSystem.target_names) do
		local target = BuildSystem.targets[tid]
		target.settings = BuildSystem:NewSettings()

		for _,hook in ipairs(target.hooks) do
			hook.Execute(target)
		end

		if target.settings.compiler == "clang" or target.settings.compiler == "clang-cl" then
			return target
		end
	end

	return nil
end

-- -----------------------------------------------------------------
-- Function:	GenerateCompileCommands
-- Description: Writes compile_commands.json used by clangd
-- -----------------------------------------------------------------
local function GenerateCompileCommands(root_path, workspace_path)
	local file = TextWriter:Open(PathJoin(workspace_path, "compile_commands.json"))

	print("- writing file: " .. file.filename)

	file:SetSeparator(',')
	file:WriteBeginBlock('[')

	-- Not sure what the benfit of generating multiple configs is and how it is interpreted by clangd
	-- Ideally there should exist one compile_commands.json per config but this is not supported by editors
	local configs_to_generate = { "debug" }
	local target = FindClangTarget()

	if target then
		print("- using clangd target: " .. target.name)

		for _,cid in ipairs(configs_to_generate) do
			local config = BuildSystem.configs[cid]
			local build_info = BuildSystem:GatherBuildInfo(target, config, true)

			for _, compile_command in ipairs(build_info.compile_commands) do
				if compile_command.compiler == "clang" or compile_command.compiler == "clang-cl" then
					local command = CleanCompilerPath(compile_command.command)

					file:WriteBeginBlock('{')
					file:Write('"directory": %s', ToJsonString(PathUtil.ToAbsolute(root_path)))
					file:Write('"file": %s', ToJsonString(compile_command.file))
					file:Write('"output": %s', ToJsonString(compile_command.output))
					file:Write('"command": %s', ToJsonString(command))
					file:WriteEndBlock('}')
				end
			end
		end
	else
		print("- error: no clang target found")
	end

	file:WriteEndBlock(']')
	file:Close()
end

-- -----------------------------------------------------------------
-- Function:	GenerateClangd
-- Description: Writes .clangd
-- -----------------------------------------------------------------
local function GenerateClangd(root_path, workspace_path)
	local file = TextWriter:Open(PathJoin(root_path, ".clangd"))

	print("- writing file: " .. file.filename)

	file:Write('# Generated at %s', os.date("%Y-%m-%d %H:%M:%S"))
	file:WriteBeginBlock('CompileFlags:')
	file:Write('CompilationDatabase: %s', workspace_path)
	file:WriteEndBlock('')
	file:Close()
end

-- -----------------------------------------------------------------
-- Function:	GenerateClangdFiles
-- Description: N/A
-- -----------------------------------------------------------------
function GenerateClangdFiles(workspace_path)
	local root_path = PathDir(workspace_path)

	GenerateCompileCommands(root_path, workspace_path)
	GenerateClangd(root_path, workspace_path)
end
