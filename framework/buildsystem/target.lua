Target = {}
TargetHooks = {}

-- -----------------------------------------------------------------
-- Function:	ImportTarget
-- Description: N/A
-- -----------------------------------------------------------------
function ImportTarget(filename)
	local temp_target = Target
	Target = {}
	Import(PathJoin(ModulePath(), filename))
	table.insert(TargetHooks, Target)
	Target = temp_target
end

-- -----------------------------------------------------------------
-- Function:	AddTarget
-- Description: N/A
-- -----------------------------------------------------------------
function AddTarget(name, filename)
	Target = {}
	TargetHooks = {}

	ImportTarget(filename)

	BuildSystem.targets[name] = {}
	BuildSystem.targets[name].hooks = TargetHooks
	BuildSystem.targets[name].name = name

	Target = {}
	TargetHooks = {}
end