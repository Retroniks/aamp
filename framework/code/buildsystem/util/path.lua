PathUtil = {}

-- -----------------------------------------------------------------
-- Function:	PathUtil.IsAbsolute
-- Description: N/A
-- -----------------------------------------------------------------
function PathUtil.IsAbsolute(path)
	-- Check for POSIX absolute path (starts with "/")
	if path:sub(1, 1) == "/" then
		return true
	end

	if family == "windows" then
		-- Check for Windows absolute path:
		-- 1. Drive letter (e.g., "C:\", "D:/")
		-- 2. UNC path (e.g., "\\Server\Share")
		if path:match("^[A-Za-z]:[\\/]") or path:match("^[\\/][\\/]") then
			return true
		end
	end

	return false
end

-- -----------------------------------------------------------------
-- Function:	PathUtil.IsRealtive
-- Description: N/A
-- -----------------------------------------------------------------
function PathUtil.IsRelative(path)
	return not PathUtil.IsAbsolute(path)
end

-- -----------------------------------------------------------------
-- Function:	PathUtil.IsFilePath
-- Description: N/A
-- -----------------------------------------------------------------
function PathUtil.IsFilePath(path)
	if not path or path == "" then
		return false
	end
	return path:sub(-1) ~= "/" and path:sub(-1) ~= "\\"
end

-- -----------------------------------------------------------------
-- Function:	PathUtil.IsDirectoryPath
-- Description: N/A
-- -----------------------------------------------------------------
function PathUtil.IsDirectoryPath(path)
	if not path then
		return false
	end
	if path == "" then
		return true
	end
	return path:sub(-1) == "/" or path:sub(-1) == "\\"
end

-- -----------------------------------------------------------------
-- Function:	PathUtil.ToWindows
-- Description: N/A
-- -----------------------------------------------------------------
function PathUtil.ToWindows(path)
	local new_path, count = string.gsub(path, "/", "\\")
	return Path(new_path)
end

-- -----------------------------------------------------------------
-- Function:	PathUtil.ToPOSIX
-- Description: N/A
-- -----------------------------------------------------------------
function PathUtil.ToPOSIX(path)
	local new_path, count = string.gsub(path, "\\", "/")
	return Path(new_path)
end

-- -----------------------------------------------------------------
-- Function:	PathUtil.ToPlatformExecutable
-- Description: Converts a pathname to the platform specific
-- 				executable pathname
-- -----------------------------------------------------------------
function PathUtil.ToPlatformExecutable(path)
	if family == "windows" and path:sub(-4) ~= ".exe" then
		-- Ensure the path ends with ".exe" on Windows
		path = path .. ".exe"
	end

	return path
end

-- -----------------------------------------------------------------
-- Function:	PathUtil.ToAbsolute
-- Description:	Converts a path relative to CWD to absolute
-- -----------------------------------------------------------------
function PathUtil.ToAbsolute(path)
	if PathUtil.IsAbsolute(path) then
		return path
	end

	return PathJoin(PathUtil.GetWorkingDirectory(), path)
end

-- -----------------------------------------------------------------
-- Function:	PathUtil.GetRelative
-- Description: Returns a relative path from base to target where
--				both paths are either relative to CWD or absolute
-- -----------------------------------------------------------------
function PathUtil.GetRelative(base, target)
	base = Path(base)
	target = Path(target)

	-- Ensure both paths are absolute
	local cwd = PathUtil.GetWorkingDirectory()
	if PathUtil.IsRelative(base) then
		base = PathJoin(cwd, base)
	end
	if PathUtil.IsRelative(target) then
		target = PathJoin(cwd, target)
	end

	-- Handle case insensitivity on Windows
	if family == "windows" then
		base = string.lower(base)
		target = string.lower(target)
	end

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
-- Function:	PathUtil.Rebase
-- Description: Returns the path relative to base if inside base, otherwise absolute
-- -----------------------------------------------------------------
function PathUtil.Rebase(base, path)
	local absolute_path = PathUtil.ToAbsolute(path)
	local base_prefix = PathUtil.ToAbsolute(base) .. "/"
	if absolute_path:sub(1, #base_prefix) == base_prefix then
		return absolute_path:sub(#base_prefix + 1)
	end

	return absolute_path
end

-- -----------------------------------------------------------------
-- Function:	PathUtil.StripLeadingPath
-- Description: N/A
-- -----------------------------------------------------------------
function PathUtil.StripLeadingPath(leading_path, path)
	if leading_path == "" then
		return path
	end
	if path == leading_path then
		return ""
	end
	if leading_path:sub(-1) ~= "/" then
		leading_path = leading_path .. "/"
	end
	assert(string.sub(path, 1, string.len(leading_path)) == leading_path, "path '" .. path .. "' does not begin with the provided leading path '" .. leading_path .. "'")
	return string.sub(path, string.len(leading_path) + 1)
end

-- -----------------------------------------------------------------
-- Function:	PathUtil.GetWorkingDirectory
-- Description: Returns the absolute current working directory
-- -----------------------------------------------------------------
function PathUtil.GetWorkingDirectory()
	return PathUtil.ToPOSIX(_bam_workpath)
end

-- -----------------------------------------------------------------
-- Function:	PathUtil.GetBamExecutablePathName
-- Description: Returns the pathname to the bam executable
-- -----------------------------------------------------------------
function PathUtil.GetBamExecutablePathName()
	local exe_path = PathUtil.ToPOSIX(_bam_exe)
	local exe_path_absolute = PathJoin(PathUtil.GetWorkingDirectory(), exe_path)

	if FileExists(exe_path_absolute) then
		-- User installed bam, use absolute path
		return exe_path_absolute
	else
		-- System installed bam
		return exe_path
	end
end

-- -----------------------------------------------------------------
-- Function:	PathUtil.GetScriptPathname
-- Description: Relative or absolute pathname to script file
-- -----------------------------------------------------------------
function PathUtil.GetScriptPathname()
	return PathUtil.ToPOSIX(ModuleFilename())
end

-- -----------------------------------------------------------------
-- Function:	PathUtil.GetScriptPathnameAbsolute
-- Description: Absolute path to script file
-- -----------------------------------------------------------------
function PathUtil.GetScriptPathnameAbsolute()
	local module_filename = PathUtil.GetScriptPathname()
	if PathUtil.IsAbsolute(module_filename) then
		return module_filename
	else
		return PathJoin(PathUtil.GetWorkingDirectory(), module_filename)
	end
end

-- -----------------------------------------------------------------
-- Function:	PathUtil.GetScriptPath
-- Description: Relative or aboslute path to script directory
-- -----------------------------------------------------------------
function PathUtil.GetScriptPath()
	return PathDir(PathUtil.GetScriptPathname())
end

-- -----------------------------------------------------------------
-- Function:	PathUtil.GetScriptPathAbsolute
-- Description: Absolute path to script directory
-- -----------------------------------------------------------------
function PathUtil.GetScriptPathAbsolute()
	return PathDir(PathUtil.GetScriptPathnameAbsolute())
end

-- -----------------------------------------------------------------
-- Function:	PathUtil.GetWorkspacePathRelative
-- Description: Relative path to workspace directory
-- -----------------------------------------------------------------
function PathUtil.GetWorkspacePathRelative()
	return PathUtil.GetRelative(PathUtil.GetWorkingDirectory(), PathUtil.GetWorkspacePathAbsolute())
end

-- -----------------------------------------------------------------
-- Function:	PathUtil.GetWorkspacePathAbsolute
-- Description: Absolute path to workspace directory
-- -----------------------------------------------------------------
function PathUtil.GetWorkspacePathAbsolute()
	return PathJoin(PathUtil.ToPOSIX(_bam_path), ".workspace")
end
