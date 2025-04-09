TextWriter = {}

-- -----------------------------------------------------------------
-- Function:	TextWriter:Open
-- Description: N/A
-- -----------------------------------------------------------------
function TextWriter:Open(filename)
	local writer = TableDeepCopy(TextWriter)
	writer.filename = filename
	writer.contents = ""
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
	self.contents = self.contents .. string.rep("\t", self.indentation) .. string.format(fmt, ...) .. "\n"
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