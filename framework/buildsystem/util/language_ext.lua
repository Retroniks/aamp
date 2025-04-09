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
	for match in (self..delimiter):gmatch("(.-)"..delimiter) do
		table.insert(result, match)
	end
	return result
end