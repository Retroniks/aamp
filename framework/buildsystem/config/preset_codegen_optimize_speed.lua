ImportConfig("preset_common.lua")

-- -----------------------------------------------------------------
-- Function:	Config:Execute
-- Description: N/A
-- -----------------------------------------------------------------
function Config:Execute()
	self.settings.cc.defines:Add("F_NO_RTTI=1")

	if self.settings.compiler == "cl" or self.settings.compiler == "clang-cl" then
		self.settings.cc.flags:Add("/MT")								-- runtime
		self.settings.cc.flags:Add("/O2")								-- maximize speed
		self.settings.cc.flags:Add("/GR-")								-- disable rtti
		self.settings.cc.flags:Add("/GS-")								-- disable security checks
		--self.settings.cc.flags:Add("/fp:fast")						-- fast floating point

		self.settings.link.flags:Add("/OPT:REF")						-- strip unreferenced
	else
		self.settings.cc.flags:Add("-O3")								-- maximize speed
		--self.settings.cc.flags:Add("-Ofast")							-- maximize speed
		--self.settings.cc.flags:Add("-fno-finite-math-only")			-- keep inf and nan when using -Ofast or -ffast-math
		self.settings.cc.flags_cxx:Add("-fno-rtti")						-- disable rtti
	end
end