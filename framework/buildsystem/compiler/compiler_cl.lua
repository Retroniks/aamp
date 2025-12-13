-- -----------------------------------------------------------------
-- Function:	SetCompilerCL
-- Description: N/A
-- -----------------------------------------------------------------
function SetCompilerCL(settings)
	SetDriversCL(settings)
	settings.compiler = "cl"

	settings.cc.flags:Add("/FC") -- full path in diagnostics, relative paths can confuse Visual Studio
end

-- -----------------------------------------------------------------
-- Function:	SetCompilerClangCL
-- Description: N/A
-- -----------------------------------------------------------------
function SetCompilerClangCL(settings)
	SetDriversCL(settings)
	settings.compiler = "cl"

	settings.cc.flags:Add("-fdiagnostics-absolute-paths") -- full path in diagnostics, relative paths can confuse Visual Studio
end