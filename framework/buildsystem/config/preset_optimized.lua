ImportConfig("preset_common.lua")

function Config:Execute()
	if self.settings.compiler == "cl" then
		self.settings.cc.flags:Add("/MT")				-- runtime
		self.settings.cc.flags:Add("/O2")				-- maximize speed
		self.settings.cc.flags:Add("/GR-")				-- disable rtti
		self.settings.cc.flags:Add("/GS-")				-- disable security checks

		self.settings.link.flags:Add("/OPT:REF")		-- strip unreferenced
	else
		self.settings.cc.flags:Add("-O3")
		self.settings.cc.flags_cxx:Add("-fno-rtti")
	end
end