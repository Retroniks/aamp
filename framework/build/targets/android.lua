function Target.Execute()
	target.settings.cc.defines:Add("F_PLATFORM_ANDROID")
	target.settings.cc.defines:Add("F_COMPILER_GCC")
	target.settings.cc.defines:Add("F_CPU_ARM")
	target.settings.cc.defines:Add("F_CPU_ENDIAN_BIG")

	ndk_path = os.getenv("ANDROID_NDK")
	toolchain_path = "toolchains/arm-eabi-4.4.0/prebuilt/windows/arm-eabi/bin"

	armeabi_path = PathJoin(ndk_path, toolchain_path)

--	os.execute("setlocal")
--	os.execute("set path=%path%;".. PathJoin(ndk_path, toolchain_path))

	SetDriversGCC(target.settings)
end
