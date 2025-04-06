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

-- -----------------------------------------------------------------
-- Function:	table.size
-- Description: N/A
-- -----------------------------------------------------------------
function table.size(table, element)
	local n = 0
	for k, v in pairs(table) do
		n = n + 1
	end
	return n
end

-- -----------------------------------------------------------------
-- Function:	string.split
-- Description: N/A
-- -----------------------------------------------------------------
function string.split(s, delimiter)
    result = {};
    for match in (s..delimiter):gmatch("(.-)"..delimiter) do
        table.insert(result, match);
    end
    return result;
end