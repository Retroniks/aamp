-- -----------------------------------------------------------------
-- Function:	SetCompilerCL
-- Description: N/A
-- -----------------------------------------------------------------
function SetCompilerCL(settings)
	SetDriversCL(settings)
	rawset(settings, "compiler", "cl")
end