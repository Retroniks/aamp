TextWriter = {}

-- -----------------------------------------------------------------
-- Function:	TextWriter:Open
-- Description: N/A
-- -----------------------------------------------------------------
function TextWriter:Open(filename)
	writer = TableDeepCopy(TextWriter)
	writer.file = assert(io.open(filename, "w"))
	writer.filename = filename
	writer.indentation = 0
	return writer
end

-- -----------------------------------------------------------------
-- Function:	TextWriter:Close
-- Description: N/A
-- -----------------------------------------------------------------
function TextWriter:Close()
	assert(self.indentation == 0)
	self.file:close()
	self.file = nil
end

-- -----------------------------------------------------------------
-- Function:	TextWriter:Indent
-- Description: N/A
-- -----------------------------------------------------------------
function TextWriter:Indent()
	self.indentation = self.indentation + 1
end

-- -----------------------------------------------------------------
-- Function:	TextWriter:Unindent
-- Description: N/A
-- -----------------------------------------------------------------
function TextWriter:Unindent()
	assert(self.indentation > 0)
	self.indentation = self.indentation - 1
end

-- -----------------------------------------------------------------
-- Function:	TextWriter:Write
-- Description: N/A
-- -----------------------------------------------------------------
function TextWriter:Write(fmt, ...)
	local formatted_str = string.rep("\t", self.indentation) .. string.format(fmt, ...)
	--print(formatted_str)
	self.file:write(formatted_str .. "\n")
end

-- -----------------------------------------------------------------
-- Function:	TextWriter:WriteBeginBlock
-- Description: N/A
-- -----------------------------------------------------------------
function TextWriter:WriteBeginBlock(fmt, ...)
	self:Write(fmt, ...)
	self:Indent()
end

-- -----------------------------------------------------------------
-- Function:	TextWriter:WriteEndBlock
-- Description: N/A
-- -----------------------------------------------------------------
function TextWriter:WriteEndBlock(fmt, ...)
	self:Unindent()
	self:Write(fmt, ...)
end