TextWriter = {}

-- -----------------------------------------------------------------
-- Function:	TextWriter:Open
-- Description: N/A
-- -----------------------------------------------------------------
function TextWriter:Open(filename)
	local writer = TableDeepCopy(TextWriter)
	writer.filename = filename
	writer.contents = ""
	writer.separator = ""
	writer.write_separator = false
	writer.indentation = 0

	TableLock(writer)

	return writer
end

-- -----------------------------------------------------------------
-- Function:	TextWriter:Close
-- Description: N/A
-- -----------------------------------------------------------------
function TextWriter:Close()
	assert(self.indentation == 0)

	-- Delay write until close to avoid the being file viewed as
	-- incomplete or corrupt by running applications
	local file = assert(io.open(self.filename, "w"))
	file:setvbuf("no")
	file:write(self.contents)
	file:close()

	self.contents = nil
end

-- -----------------------------------------------------------------
-- Function:	TextWriter:SetSeparator
-- Description: N/A
-- -----------------------------------------------------------------
function TextWriter:SetSeparator(separator)
	self.separator = separator .. "\n"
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
	self:WriteSeparator()
	self.contents = self.contents .. string.rep("\t", self.indentation) .. string.format(fmt, ...)
	self.write_separator = true
end

-- -----------------------------------------------------------------
-- Function:	TextWriter:WriteBeginBlock
-- Description: N/A
-- -----------------------------------------------------------------
function TextWriter:WriteBeginBlock(fmt, ...)
	self:Write(fmt, ...)
	self:Indent()
	self.write_separator = false
end

-- -----------------------------------------------------------------
-- Function:	TextWriter:WriteEndBlock
-- Description: N/A
-- -----------------------------------------------------------------
function TextWriter:WriteEndBlock(fmt, ...)
	self.write_separator = false
	self:Unindent()
	self:Write(fmt, ...)
	self.write_separator = true
end

-- -----------------------------------------------------------------
-- Function:	TextWriter:WriteSeparator
-- Description: N/A
-- -----------------------------------------------------------------
function TextWriter:WriteSeparator()
	if self.write_separator and self.separator ~= "" then
		self.contents = self.contents .. self.separator -- separator includes a new line character
	elseif self.contents ~= "" then
		self.contents = self.contents .. "\n"
	end

	self.write_separator = false
end