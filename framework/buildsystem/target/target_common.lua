if arch == "amd64" then
	BuildSystem:AddHint("arch:sse4")	-- Target SSE4
	BuildSystem:AddHint("arch:avx")		-- Target AVX
	BuildSystem:AddHint("arch:avx2")	-- Target AVX2
	BuildSystem:AddHint("arch:avx512")	-- Target AVX512
end

function Target:Execute()
end