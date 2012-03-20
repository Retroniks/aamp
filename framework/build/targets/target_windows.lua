--AddUnit(PathJoin(buildsystem.framework_path, "sdk/glfw"))
--AddUnit(PathJoin(buildsystem.framework_path, "drv/input_glfw"))
--AddUnit(PathJoin(buildsystem.framework_path, "drv/audio_portaudio"))

function Target.Execute()
	target.settings.cc.defines:Add("F_PLATFORM_WINDOWS")
	target.settings.cc.defines:Add("F_COMPILER_CL")
	target.settings.cc.defines:Add("F_CPU_X86")
	target.settings.cc.defines:Add("F_CPU_ENDIAN_LITTLE")
end
