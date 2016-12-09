Config = {}
ConfigHooks = {}
ConfigNames = {}

function ImportConfig(filename)
	-- Check for duplicate include
	if table.contains(ConfigNames, filename) then
		return
	end

	local temp_config = Config
	Config = {}
	Import(PathJoin(ModulePath(), filename))
	table.insert(ConfigHooks, Config)
	table.insert(ConfigNames, filename)
	Config = temp_config
end

function AddConfig(name, filename)
	Config = {}
	ConfigHooks = {}
	ConfigNames = {}

	ImportConfig(filename)

	buildsystem.configs[name] = {}
	buildsystem.configs[name].filename = filename
	buildsystem.configs[name].name = name
	buildsystem.configs[name].hooks = ConfigHooks

	Config = {}
	ConfigHooks = {}
	ConfigNames = {}
end
