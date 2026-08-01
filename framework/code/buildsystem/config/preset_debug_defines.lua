-- -----------------------------------------------------------------
-- Function:	Config:Execute
-- Description: N/A
-- -----------------------------------------------------------------
function Config:Execute()
	self.settings.cc.defines:Add("F_DEBUG=1")
	self.settings.cc.defines:Add("F_ENABLE_ASSERT=1")
	self.settings.cc.defines:Add("F_ENABLE_STRINGHASH_DEBUG=1")			-- keep the original strings in FStringHash
end
