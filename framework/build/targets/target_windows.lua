function Target.Execute()
	local x64 = os.getenv("PLATFORM") == "X64"

	target.settings.cc.defines:Add("F_PLATFORM_WINDOWS")
	target.settings.cc.defines:Add("F_COMPILER_CL")
	target.settings.cc.defines:Add("F_CPU_X86")
	target.settings.cc.defines:Add("F_CPU_ENDIAN_LITTLE")
	target.settings.cc.defines:Add("_HAS_ITERATOR_DEBUGGING=0")

	target.settings.link.libs:Add("dbghelp")

	if not x64 then
		target.settings.cc.flags:Add("/arch:SSE2")	-- SSE required for fast int-float conversions
	else
		target.settings.config_ext = "64"
	end
end
