PathUtil = {}

-- -----------------------------------------------------------------
-- Function:	PathUtil.ToWindows
-- Description: N/A
-- -----------------------------------------------------------------
function PathUtil.ToWindows(path)
	local new_path, count = string.gsub(path, "/", "\\")
	return new_path
end

-- -----------------------------------------------------------------
-- Function:	PathUtil.ToPOSIX
-- Description: N/A
-- -----------------------------------------------------------------
function PathUtil.ToPOSIX(path)
	local new_path, count = string.gsub(path, "\\", "/")
	return new_path
end

-- -----------------------------------------------------------------
-- Function:	PathUtil.CWD
-- Description: Returns the absolute current working directory
-- -----------------------------------------------------------------
function PathUtil.CWD()
	return PathUtil.ToPOSIX(_bam_workpath)
end

-- -----------------------------------------------------------------
-- Function:	PathUtil.BamPathAbsolute
-- Description: Returns the absolute path to the bam executable
-- -----------------------------------------------------------------
function PathUtil.BamPathAbsolute()
	local exe_path = PathUtil.ToPOSIX(_bam_exe)
	local exe_path_absolute = PathJoin(PathUtil.CWD(), exe_path)

	if FileExists(exe_path_absolute) then
		-- User installed bam, use absolute path
		return exe_path_absolute
	else
		-- System installed bam
		return exe_path
	end
end

-- -----------------------------------------------------------------
-- Function:	PathUtil.ModuleFilenameAbsolute
-- Description: Absolute path to script file
-- -----------------------------------------------------------------
function PathUtil.ModuleFilenameAbsolute()
	return PathJoin(PathUtil.CWD(), PathUtil.ToPOSIX(ModuleFilename()))
end

-- -----------------------------------------------------------------
-- Function:	PathUtil.ModuleFilename
-- Description: Relative path to script file
-- -----------------------------------------------------------------
function PathUtil.ModuleFilename()
	local cwd = PathUtil.CWD()
	local module_path = PathUtil.ModuleFilenameAbsolute()
	return PathUtil.SubtractAbsolute(cwd, module_path)
end

-- -----------------------------------------------------------------
-- Function:	PathUtil.ModulePathAbsolute
-- Description: Absolute path to script directory
-- -----------------------------------------------------------------
function PathUtil.ModulePathAbsolute()
	return PathUtil.ToPOSIX(_bam_path)
end

-- -----------------------------------------------------------------
-- Function:	PathUtil.ModulePath
-- Description: Relative path to script directory
-- -----------------------------------------------------------------
function PathUtil.ModulePath()
	return PathDir(PathUtil.ModuleFilename())
end

-- -----------------------------------------------------------------
-- Function:	PathUtil.WorkspacePath
-- Description: Relative path to workspace directory
-- -----------------------------------------------------------------
function PathUtil.WorkspacePath()
	local cwd = PathUtil.CWD()
	local absolute_path = PathJoin(PathUtil.ModulePathAbsolute(), ".workspace")
	return PathUtil.SubtractAbsolute(cwd, absolute_path)
end

-- -----------------------------------------------------------------
-- Function:	PathUtil.WorkspacePathAbsolute
-- Description: Absolute path to workspace directory
-- -----------------------------------------------------------------
function PathUtil.WorkspacePathAbsolute()
	return PathJoin(PathUtil.ModulePathAbsolute(), ".workspace")
end

-- -----------------------------------------------------------------
-- Function:	PathUtil.StripLeadingPath
-- Description: N/A
-- -----------------------------------------------------------------
function PathUtil.StripLeadingPath(leading_path, path)
	leading_path = PathJoin(leading_path, "/")
	assert(string.sub(path, 1, string.len(leading_path)) == leading_path, "path '" .. path .. "' does not begin with the provided leading path '" .. leading_path .. "'")
	return string.sub(path, string.len(leading_path) + 1)
end

-- -----------------------------------------------------------------
-- Function:	PathUtil.SubtractAbsolute
-- Description: Returns a relative path from base to target where
--				both paths must be absolute
-- -----------------------------------------------------------------
function PathUtil.SubtractAbsolute(base, target)
	base = Path(base)
	target = Path(target)

	local function split_path(path)
		local parts = {}
		for part in string.gmatch(path, "[^/]+") do
			table.insert(parts, part)
		end
		return parts
	end

	local function join_path(parts)
		return table.concat(parts, "/")
	end

	local base_parts = split_path(base)
	local target_parts = split_path(target)

	-- Find common prefix length
	local i = 1
	while i <= #base_parts and i <= #target_parts and base_parts[i] == target_parts[i] do
		i = i + 1
	end

	-- Go up from base to the common ancestor
	local up = {}
	for j = i, #base_parts do
		table.insert(up, "..")
	end

	-- Add the remaining part of the target path
	for j = i, #target_parts do
		table.insert(up, target_parts[j])
	end

	return join_path(up)
end

-- -----------------------------------------------------------------
-- Function:	PathUtil.SubtractRelativeCWD
-- Description: Returns a relative path from base to target where
--				both must be relative to current working directory
-- -----------------------------------------------------------------
function PathUtil.SubtractRelativeCWD(base_rel, target_rel)
	local cwd = PathUtil.CWD()
	local base = PathJoin(cwd, base_rel)
	local target = PathJoin(cwd, target_rel)
	return PathUtil.SubtractAbsolute(base, target)
end