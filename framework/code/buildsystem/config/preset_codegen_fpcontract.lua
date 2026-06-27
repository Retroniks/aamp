ImportConfig("preset_common.lua")

BuildSystem:AddOption("nofpcontract") -- Disable fused multiply-add optimizations

-- -----------------------------------------------------------------
-- Function:	Config:Execute
-- Description: N/A
-- -----------------------------------------------------------------
function Config:Execute(target)
	if target:HasOption("nofpcontract") then
		return
	end

	if self.settings.compiler == "cl" or self.settings.compiler == "clang-cl" then
		self.settings.cc.flags:Add("/fp:contract")						-- fused multiply-add (requires /fp:precise, default)
	else
		self.settings.cc.flags:Add("-ffp-contract=fast")				-- fused multiply-add across statements
	end
end
