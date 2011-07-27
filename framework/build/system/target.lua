Target = {}
TargetHooks = {}

function ImportTarget(filename)
	local temp_target = Target
	Target = {}
	Import(PathJoin(ModulePath(), filename))
	table.insert(TargetHooks, Target)
	Target = temp_target
end

function AddTarget(name, filename)
	Target = {}
	TargetHooks = {}
	ImportTarget(filename)
	system.targets[name] = {}
	system.targets[name].hooks = TargetHooks
	system.targets[name].name = name
	Target = {}
	TargetHooks = {}
end
