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
	system.configs[name] = {}
	system.configs[name].filename = filename
	system.configs[name].name = name
	system.configs[name].hooks = ConfigHooks
	Config = {}
	ConfigHooks = {}
end
