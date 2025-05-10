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
-- Function:	table.keys
-- Description: Returns a table with the keys of the input table
-- -----------------------------------------------------------------
function table:keys()
	local keys = {}
	for k,v in pairs(self) do
		table.insert(keys, k)
	end
	table.sort(keys)
	return keys
end

-- -----------------------------------------------------------------
-- Function:	table.values
-- Description: Returns a table with the values of the input table
-- -----------------------------------------------------------------
function table:values()
	local keys = table.keys(self)
	local values = {}
	for i,k in ipairs(keys) do
		values[i] = self[k]
	end
	return values
end

-- -----------------------------------------------------------------
-- Function:	table.contains
-- Description: Checks if a table contains an element using slow linear search
-- -----------------------------------------------------------------
function table:contains(element)
	for _, value in pairs(self) do
		if value == element then
			return true
		end
	end
	return false
end

-- -----------------------------------------------------------------
-- Function:	table.size
-- Description: N/A
-- -----------------------------------------------------------------
function table:size(element)
	local n = 0
	for k, v in pairs(self) do
		n = n + 1
	end
	return n
end

-- -----------------------------------------------------------------
-- Function:	string.split
-- Description: N/A
-- -----------------------------------------------------------------
function string:split(delimiter)
	local result = {}
	if self:len() > 0 then
		for match in (self..delimiter):gmatch("(.-)"..delimiter) do
			table.insert(result, match)
		end
	end
	return result
end

-- -----------------------------------------------------------------
-- Function:	string.strip_common_prefix
-- Description:	Returns the remaining parts of both strings after removing the shared prefix
--				and a boolean indicating if a common prefix was found
-- -----------------------------------------------------------------
function string:strip_common_prefix(other)
    local i = 1
    local len = math.min(#self, #other)
    
    while i <= len and self:sub(i, i) == other:sub(i, i) do
        i = i + 1
    end

    -- i is now the first position where the characters differ
    return self:sub(i), i > 1
end