// ----------------------------------------------------------------
// File: common.cpp
//
// Copyright (C) Marcus Buretorp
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
	static const FPath UserProfilePath = FPath::ConstructDirectory(FStringTools::ExpandEnvironmentVariables("%HOME%/.config/aamp/"));
#endif

	static bool bFirst = true;
	if (bFirst)
	{
		F_VERIFY(UserProfilePath.CreateDirectoriesOnDisk());
		bFirst = false;
	}

	return UserProfilePath;
}
