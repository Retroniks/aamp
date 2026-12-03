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
-- Description: Requests yes/no user input and returns true/false
-- -----------------------------------------------------------------
function Ask(prompt)
	repeat
		io.write(prompt .. " [y/n]: ")

		local key = io.read()
		if key == "y" then
			return true
		elseif key == "n" then
			return false
		end

		print("y or n expected, try again:")
	until false
end

-- -----------------------------------------------------------------
-- Function:	RequestChoice
-- Description: Request user input with custom choices
-- -----------------------------------------------------------------
function RequestChoice(prompt, choices)
	assert(#choices >= 2)

	local choices_string = ""--table.concat(choices, ", ")
	for i, choice in ipairs(choices) do
		if i > 1 then
			choices_string = choices_string .. ", "
		end
		choices_string = choices_string .. i .. ": " .. choice
	end

	repeat
		io.write(prompt .. " [" .. choices_string .. "]: ")

		local choice = io.read()
		if tonumber(choice) then
			local index = tonumber(choice)
			if index >= 1 and index <= #choices then
				return choices[index]
			end
		elseif table.contains(choices, choice) then
			return choice
		end

		print("invalid choice, try again:")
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

-- -----------------------------------------------------------------
-- Function:	ToQuotedString
-- Description: Converts a string to a quoted string
--				abc -> "abc"
-- -----------------------------------------------------------------
function ToQuotedString(x)
	if string.sub(x, 1, 1) == '"' and string.sub(x, -1) == '"' then
		-- Already quoted so just return it
		return x
	end
	return '"' .. x .. '"'
end

-- -----------------------------------------------------------------
-- Function:	ToShellQuotedString
-- Description: Quote literal text as a single POSIX shell argument
-- -----------------------------------------------------------------
function ToShellQuotedString(x)
	return "'" .. x:gsub("'", "'\\''") .. "'"
end

-- -----------------------------------------------------------------
-- Function:	ToUnquotedString
-- Description: Converts a quoted string to an unquoted string
--				"abc" -> abc
-- -----------------------------------------------------------------
function ToUnquotedString(x)
	if string.sub(x, 1, 1) == '"' and string.sub(x, -1) == '"' then
		local quoted_string = string.sub(x, 2, -2)
		return quoted_string
	else
		return x
	end
end

-- -----------------------------------------------------------------
-- Function:	ToEscapedString
-- Description: Converts 'Some "command" line' to 'Some \"command\" line'
-- -----------------------------------------------------------------
function ToEscapedString(x)
	local escaped_string = string.gsub(x, '([^\\])"', '%1\\"')
	return escaped_string
end

-- -----------------------------------------------------------------
-- Function:	ToJsonString
-- Description: Quote text as a JSON string with backslashes and quotes escaped
-- -----------------------------------------------------------------
function ToJsonString(x)
	return '"' .. (x:gsub('[\\"]', '\\%0')) .. '"'
end