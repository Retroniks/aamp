ImportConfig("preset_common.lua")
ImportConfig("preset_codegen_fpcontract.lua")

-- -----------------------------------------------------------------
-- Function:	Config:Execute
-- Description: N/A
-- -----------------------------------------------------------------
function Config:Execute()
	self.settings.cc.defines:Add("F_NO_RTTI=1")

	if self.settings.compiler == "cl" or self.settings.compiler == "clang-cl" then
		self.settings.cc.flags:Add("/MD")								-- runtime
		self.settings.cc.flags:Add("/O2")								-- maximize speed
		self.settings.cc.flags:Add("/GR-")								-- disable rtti
		self.settings.cc.flags:Add("/GS-")								-- disable security checks
		self.settings.cc.flags:Add("/Gw")								-- global data in separate sections for /OPT:REF
		self.settings.cc.defines:Add("_HAS_STATIC_RTTI=0")				-- keep std::function from using typeid
		self.settings.link.flags:Add("/OPT:REF")						-- strip unreferenced
		self.settings.link.flags:Add("/NODEFAULTLIB:libcmt")			-- ignore release runtime in precompiled SDL3 libs
	else
		self.settings.cc.flags:Add("-O3")								-- maximize speed
		self.settings.cc.flags_cxx:Add("-fno-rtti")						-- disable rtti
	end
end