ImportConfig("preset_common.lua")

BuildSystem:AddOption("nofpfast") -- Disable fast floating point optimizations

-- -----------------------------------------------------------------
-- Function:	Config:Execute
-- Description: N/A
-- -----------------------------------------------------------------
function Config:Execute(target)
	if target:HasOption("nofpfast") then
		return
	end

	if self.settings.compiler == "cl" or self.settings.compiler == "clang-cl" then
		self.settings.cc.flags:Add("/fp:fast")							-- fast floating point
	elseif self.settings.compiler == "clang" then
		self.settings.cc.flags:Add("-ffp-model=fast")					-- fast floating point
		self.settings.cc.flags:Add("-fno-finite-math-only")				-- keep inf and nan
	elseif self.settings.compiler == "gcc" then
		self.settings.cc.flags:Add("-ffast-math")						-- fast floating point
		self.settings.cc.flags:Add("-fno-finite-math-only")				-- keep inf and nan
	else
		error("unsupported compiler")
	end
end