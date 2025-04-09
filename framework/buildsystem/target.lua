Target = {}
TargetHooks = {}

-- -----------------------------------------------------------------
-- Function:	ImportTarget
-- Description: N/A
-- -----------------------------------------------------------------
function ImportTarget(filename)
	local temp_target = Target
	Target = {}
	Import(filename)
	table.insert(TargetHooks, Target)
	Target = temp_target
end

-- -----------------------------------------------------------------
-- Function:	AddTarget
-- Description: N/A
-- -----------------------------------------------------------------
function BuildSystem:AddTarget(name, filename)
	Target = {}
	TargetHooks = {}

	ImportTarget(filename)

	self.targets[name] = {}
	self.targets[name].hooks = TargetHooks
	self.targets[name].name = name

	Target = {}
	TargetHooks = {}
end