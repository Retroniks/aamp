-- -----------------------------------------------------------------
-- Function:	BuildClangdCommandInfo
-- Description: Strips the compiler path and rebases paths to the root, returns nil if not clang
-- -----------------------------------------------------------------
local function BuildClangdCommandInfo(root_path, compile_command)
	local command = compile_command.command
	local compiler_path, args
	if command:sub(1, 1) == '"' then
		compiler_path, args = command:match('^"(.-)"(.*)')
	else
		compiler_path, args = command:match('^(%S+)(.*)')
	end

	local compiler = compiler_path and compiler_path:match("[^/\\]+$")
	if not compiler or not compiler:match("^clang") then
		return nil
	end

	local file = compile_command.file
	local source_file = PathUtil.Rebase(root_path, file)
	command = compiler .. args:sub(1, #args - #file) .. source_file
	command = command:gsub('%-I"([^"]*)"', function(path) return '-I"' .. PathUtil.Rebase(root_path, path) .. '"' end)

	return source_file, command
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

	-- Not sure what the benefit of generating multiple configs is and how it is interpreted by clangd
	-- Ideally there should exist one compile_commands.json per config but this is not supported by editors
	local configs_to_generate = { "debug" }
	local target = FindClangTarget()

	if target then
		print("- using clangd target: " .. target.name)

		for _,cid in ipairs(configs_to_generate) do
			local config = BuildSystem.configs[cid]
			local build_info = BuildSystem:GatherBuildInfo(target, config, true)

			for _,compile_command in ipairs(build_info.compile_commands) do
				local source_file, command = BuildClangdCommandInfo(root_path, compile_command)
				if source_file then
					file:WriteBeginBlock('{')
					file:Write('"directory": %s', ToJsonString(root_path))
					file:Write('"file": %s', ToJsonString(source_file))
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
	file:Write('CompilationDatabase: %s', PathUtil.GetRelative(root_path, workspace_path))
	file:WriteEndBlock('')
	file:Close()
end

-- -----------------------------------------------------------------
-- Function:	GenerateClangdFiles
-- Description: N/A
-- -----------------------------------------------------------------
function GenerateClangdFiles(workspace_path)
	local root_path = PathUtil.GetScriptPathAbsolute()

	GenerateCompileCommands(root_path, workspace_path)
	GenerateClangd(root_path, workspace_path)
end
