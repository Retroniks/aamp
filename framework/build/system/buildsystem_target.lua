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
	buildsystem.targets[name] = {}
	buildsystem.targets[name].hooks = TargetHooks
	buildsystem.targets[name].name = name
	Target = {}
	TargetHooks = {}
end
