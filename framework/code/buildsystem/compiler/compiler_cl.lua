-- -----------------------------------------------------------------
-- Function:	SetCompilerCL
-- Description: N/A
-- -----------------------------------------------------------------
function SetCompilerCL(settings)
	SetDriversCL(settings)
	settings.cc.defines:Add("F_COMPILER_CL=1")
	settings.cc.flags:Add("/FC")										-- full path in diagnostics, relative paths can confuse Visual Studio
	settings.compiler = "cl"
end

-- -----------------------------------------------------------------
-- Function:	SetCompilerClangCL
-- Description: N/A
-- -----------------------------------------------------------------
function SetCompilerClangCL(settings)
	SetDriversCL(settings)
	settings.cc.defines:Add("F_COMPILER_CLANG=1")
	settings.cc.flags:Add("-fdiagnostics-absolute-paths")				-- full path in diagnostics, relative paths can confuse Visual Studio
	settings.compiler = "clang-cl"
end