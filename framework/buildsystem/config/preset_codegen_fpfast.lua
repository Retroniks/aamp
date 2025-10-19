ImportConfig("preset_common.lua")

BuildSystem:AddOption("fpfast") -- Enable fast floating point optimizations

-- -----------------------------------------------------------------
-- Function:	Config:Execute
-- Description: N/A
-- -----------------------------------------------------------------
function Config:Execute(target)
	-- fast floating point is disabled by default
	if target:HasOption("fpfast") then
		if self.settings.compiler == "cl" or self.settings.compiler == "clang-cl" then
			self.settings.cc.flags:Add("/fp:fast")						-- fast floating point
		else
			self.settings.cc.flags:Add("-fp-model=fast")				-- link-time optimizations (auto = number of threads)
			self.settings.cc.flags:Add("-fno-finite-math-only")			-- keep inf and nan
		end
	end
end