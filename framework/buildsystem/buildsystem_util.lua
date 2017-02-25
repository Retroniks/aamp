SettingsUtil = {}

-- -----------------------------------------------------------------
-- Function:	DisableWarnings
-- Description: N/A
-- -----------------------------------------------------------------
function SettingsUtil.DisableWarnings(settings)
	if settings.compiler == "cl" then
		settings.cc.flags:Remove("/analyze")
		settings.cc.flags:Remove("/W1")
		settings.cc.flags:Remove("/W2")
		settings.cc.flags:Remove("/W3")
		settings.cc.flags:Add("/w")
	else
		settings.cc.flags:Add("-w")
		settings.cc.flags:Remove("-ansi")
	end
end

-- -----------------------------------------------------------------
-- Function:	Deoptimize
-- Description: N/A
-- -----------------------------------------------------------------
function SettingsUtil.Deoptimize(settings)
	if settings.compiler == "cl" then
		settings.cc.flags:Remove("/O1")
		settings.cc.flags:Remove("/O2")
		settings.cc.flags:Remove("/Ox")
		settings.cc.flags:Add("/Od")
		settings.cc.flags:Add("/Z7")
	else
		settings.cc.flags:Remove("-O3")
		settings.cc.flags:Remove("-O2")
		settings.cc.flags:Remove("-O1")
		settings.cc.flags:Add("-g")
	end
end

-- -----------------------------------------------------------------
-- Function:	SplitString
-- Description: N/A
-- -----------------------------------------------------------------
function SplitString(s, delimiter)
    result = {};
    for match in (s..delimiter):gmatch("(.-)"..delimiter) do
        table.insert(result, match);
    end
    return result;
end

-- -----------------------------------------------------------------
-- Function:	ModulePath
-- Description: N/A
-- -----------------------------------------------------------------
function ModulePath()
	if ModuleFilename() then
		return PathDir(ModuleFilename())
	end
	return ""
end

-- -----------------------------------------------------------------
-- Function:	WinPath
-- Description: N/A
-- -----------------------------------------------------------------
function WinPath(path)
	return string.gsub(path, '/', '\\')
end

-- -----------------------------------------------------------------
-- Function:	FileExists
-- Description: N/A
-- -----------------------------------------------------------------
function FileExists(name)
	local f = io.open(name, "r")
	if f ~= nil then
		io.close(f)
		return true
	else
		return false
	end
end

-- -----------------------------------------------------------------
-- Function:	ripairs
-- Description: N/A
-- -----------------------------------------------------------------
function ripairs(t)
	local function ripairs_it(t,i)
		i=i-1
		local v=t[i]
		if v==nil then return v end
		return i,v
	end
	return ripairs_it, t, #t+1
end

-- -----------------------------------------------------------------
-- Function:	table.contains
-- Description: N/A
-- -----------------------------------------------------------------
function table.contains(table, element)
	for _, value in pairs(table) do
		if value == element then
			return true
		end
	end
	return false
end
