ImportConfig("preset_debug.lua")

function Config:Execute()
	self.settings.config_ext = "_d"
	self.settings.cc.defines:Add("DEBUG=1")
	self.settings.cc.defines:Add("_DEBUG=1")
	self.settings.cc.defines:Add("F_DEBUG=1")
	self.settings.cc.defines:Add("F_NATIVE_RTTI=1")
	self.settings.cc.defines:Add("F_ENABLE_ASSERT=1")

	if self.settings.compiler == "cl" then
		self.settings.cc.defines:Add("F_ENABLE_MEMDEBUG=1")
	end
end