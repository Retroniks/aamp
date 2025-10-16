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
	local configs_to_generate = { "debug" }--BuildSystem.config_names
	local tid, target = BuildSystem:GetDefaultTarget()

	for _,cid in ipairs(BuildSystem.config_names) do
		local config = BuildSystem.configs[cid]
		local build_info = BuildSystem:GatherBuildInfo(target, config, true)

		for _, compile_command in ipairs(build_info.compile_commands) do
			if compile_command.compiler == "clang" then
				file:WriteBeginBlock('{')
				file:Write('"directory": "%s"', PathUtil.ToAbsolute(root_path))
				file:Write('"file": "%s"', compile_command.file)
				file:Write('"output": "%s"', compile_command.output)
				file:Write('"command": "%s"', ToEscapedString(compile_command.command))
				file:WriteEndBlock('}')
			end
		end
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
