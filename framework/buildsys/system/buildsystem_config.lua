Config = {}
ConfigHooks = {}

function ImportConfig(filename)
	local temp_config = Config
	Config = {}
	Import(PathJoin(ModulePath(), filename))
	table.insert(ConfigHooks, Config)
	Config = temp_config
end

function AddConfig(name, filename)
	Config = {}
	ConfigHooks = {}
	ImportConfig(filename)
	buildsystem.configs[name] = {}
	buildsystem.configs[name].filename = filename
	buildsystem.configs[name].name = name
	buildsystem.configs[name].hooks = ConfigHooks
	Config = {}
	ConfigHooks = {}
end
