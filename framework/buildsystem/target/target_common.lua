if arch == "amd64" then
	BuildSystem:AddOption("arch:sse4")		-- Target SSE4
	BuildSystem:AddOption("arch:avx")		-- Target AVX
	BuildSystem:AddOption("arch:avx2")		-- Target AVX2
	BuildSystem:AddOption("arch:avx512")	-- Target AVX512
end

function Target:Execute()
end