-- -----------------------------------------------------------------
-- Function:	GetScriptArgBool
-- Description: N/A
-- -----------------------------------------------------------------
function GetScriptArgBool(name, default_value)
	local arg = ScriptArgs[name]
	if arg == nil then
		return default_value
	else
		if arg == "1" or arg == "true" then
			return true
		elseif arg == "0" or arg == "false" then
			return false
		else
			print("buildsystem: Invalid value for argument '" .. name .. "'")
			return default_value
		end
	end
end

-- -----------------------------------------------------------------
-- Function:	Ask
-- Description: Prints a yes/no prompt, waits for input and returns a bool
-- -----------------------------------------------------------------
function Ask(question)
	repeat
		io.write(question .. " [y/n]: ")
		local key = io.read()
		if key == "y" then
			return true
		elseif key == "n" then
			return false
		else
			print("y or n expected, try again:")
		end
	until false
end

-- -----------------------------------------------------------------
-- Function:	FileExists
-- Description: N/A
-- -----------------------------------------------------------------
function FileExists(filename)
	local f = io.open(filename, "r")
	if f then
		io.close(f)
		return true
	else
		return false
	end
end