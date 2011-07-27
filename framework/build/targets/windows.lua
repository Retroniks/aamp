function Target.Execute()
	target.settings.cc.defines:Add("F_PLATFORM_WINDOWS")
	target.settings.cc.defines:Add("F_COMPILER_CL")
	target.settings.cc.defines:Add("F_CPU_X86")
	target.settings.cc.defines:Add("F_CPU_ENDIAN_LITTLE")
	target.settings.cc.defines:Add("F_CPU_X86")
	target.settings.cc.defines:Add("F_CPU_ENDIAN_LITTLE")
end
