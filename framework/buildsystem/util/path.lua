PathUtil = {}

-- -----------------------------------------------------------------
-- Function:	PathUtil.CWD
-- Description: Returns the absolute current working directory
-- -----------------------------------------------------------------
function PathUtil.CWD()
	return PathUtil.ToForwardSlash(_bam_workpath)
end

-- -----------------------------------------------------------------
-- Function:	PathUtil.BamPathFull
-- Description: Returns the absolute path to the bam executable
-- -----------------------------------------------------------------
function PathUtil.BamPathFull()
	local exe_path = PathUtil.ToForwardSlash(_bam_exe)
	local exe_path_full = PathJoin(PathUtil.CWD(), exe_path)

	if FileExists(exe_path_full) then
		-- User installed bam, use absolute path
		return exe_path_full
	else
		-- System installed bam
		return exe_path
	end
end

-- -----------------------------------------------------------------
-- Function:	PathUtil.ModulePathFull
-- Description: Absolute path to script directory
-- -----------------------------------------------------------------
function PathUtil.ModulePathFull()
	return PathUtil.ToForwardSlash(_bam_path)
end

-- -----------------------------------------------------------------
-- Function:	PathUtil.ModulePath
-- Description: Relative or absolute path to script directory
--				depending on the argument passed to bam
-- -----------------------------------------------------------------
function PathUtil.ModulePath()
	return PathDir(PathUtil.ModuleFilename())
end

-- -----------------------------------------------------------------
-- Function:	PathUtil.ModuleFilename
-- Description: Relative or absolute path to script file
--				depending on the argument passed to bam
-- -----------------------------------------------------------------
function PathUtil.ModuleFilename()
	return PathUtil.ToForwardSlash(ModuleFilename())
end

-- -----------------------------------------------------------------
-- Function:	PathUtil.ModuleFilename
-- Description: Absolute path to script file
-- -----------------------------------------------------------------
function PathUtil.ModuleFilenameFull()
	return PathJoin(PathUtil.CWD(), PathUtil.ModuleFilename())
end

-- -----------------------------------------------------------------
-- Function:	PathUtil.WorkspacePath
-- Description: Absolute path to workspace directory
-- -----------------------------------------------------------------
function PathUtil.WorkspacePath()
	if GetScriptArgBool("workspace.cwd", false) then
		return PathJoin(PathUtil.CWD(), ".workspace")
	else
		return PathJoin(PathUtil.ModulePathFull(), ".workspace")
	end
end

-- -----------------------------------------------------------------
-- Function:	PathUtil.ToBackslash
-- Description: N/A
-- -----------------------------------------------------------------
function PathUtil.ToBackslash(path)
	local new_path, count = string.gsub(path, "/", "\\")
	return new_path
end

-- -----------------------------------------------------------------
-- Function:	PathUtil.ToForwardSlash
-- Description: N/A
-- -----------------------------------------------------------------
function PathUtil.ToForwardSlash(path)
	local new_path, count = string.gsub(path, "\\", "/")
	return new_path
end

-- -----------------------------------------------------------------
-- Function:	PathUtil.StripLeadingPath
-- Description: N/A
-- -----------------------------------------------------------------
function PathUtil.StripLeadingPath(leading_path, path)
	leading_path = PathJoin(leading_path, "/")
	assert(string.sub(path, 1, string.len(leading_path)) == leading_path, "Path '" .. path .. "' does not begin with the provided leading path '" .. leading_path .. "'")
	return string.sub(path, string.len(leading_path) + 1)
end

-- -----------------------------------------------------------------
-- Function:	PathUtil.StripLeadingModulePath
-- Description: N/A
-- -----------------------------------------------------------------
function PathUtil.StripLeadingModulePath(path)
	return PathUtil.StripLeadingPath(PathUtil.ModulePath(), path)
end