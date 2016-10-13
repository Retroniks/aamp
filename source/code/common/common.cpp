// ----------------------------------------------------------------
// File: common.cpp
//
// Copyright (C) Markus Buretorp
// ----------------------------------------------------------------

#include "common.h"

// ----------------------------------------------------------------
// Function:	AGetUserProfileDirectory
// Description: N/A
// ----------------------------------------------------------------
const FPath& AGetUserProfileDirectory()
{
#ifdef F_PLATFORM_WINDOWS
	static const FPath UserProfilePath = FPath::ConstructDirectory(FStringTools::ExpandEnvironmentVariables("%USERPROFILE%/aamp/"));
#else
	static const FPath UserProfilePath = FPath::ConstructDirectory(FStringTools::ExpandEnvironmentVariables("%USERPROFILE%/.aamp/"));
#endif

	static bool bFirst = true;
	if (bFirst)
	{
		F_VERIFY(UserProfilePath.CreateDirectoriesOnDisk());
		bFirst = false;
	}

	return UserProfilePath;
}
